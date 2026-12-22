/*
 * Copyright (C) 2016-2023  Davidson Francis <davidsondfgl@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>

#ifndef _WIN32
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#else
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef int socklen_t;
#endif

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

#include <unistd.h>

#include "utf8.h"
#include "ws.h"

struct ws_connection
{
	int client_sock;
	int state;
	struct ws_server ws_srv;
	pthread_mutex_t mtx_state;
	pthread_cond_t cnd_state_close;
	pthread_t thrd_tout;
	bool close_thrd;
	pthread_mutex_t mtx_snd;
	char ip[1025];
	char port[32];
	int32_t last_pong_id;
	int32_t current_ping_id;
	pthread_mutex_t mtx_ping;
	void *connection_context;
	ws_cli_conn_t client_id;
};

static struct ws_connection *get_client_by_cid(ws_cli_conn_t cid);
static struct ws_connection client_socks[MAX_CLIENTS];
static uint32_t timeout;

#define CLIENT_VALID(cli)                          \
	((cli) != NULL && (cli) >= &client_socks[0] && \
		(cli) <= &client_socks[MAX_CLIENTS - 1] && \
		(cli)->client_sock > -1)

void *ws_get_server_context(ws_cli_conn_t cli)
{
	struct ws_connection *client = get_client_by_cid(cli);
	if (!CLIENT_VALID(client))
		return NULL;
	return client->ws_srv.context;
}

void ws_set_connection_context(ws_cli_conn_t client, void *ptr)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return;
	cli->connection_context = ptr;
}

void *ws_get_connection_context(ws_cli_conn_t client)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return NULL;
	return cli->connection_context;
}

struct ws_frame_data
{
	unsigned char frm[MESSAGE_LENGTH];
	unsigned char *msg;
	unsigned char msg_ctrl[125];
	size_t cur_pos;
	size_t amt_read;
	int frame_type;
	uint64_t frame_size;
	int error;
	struct ws_connection *client;
};

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

#define panic(s)   \
	do             \
	{              \
		perror(s); \
		exit(-1);  \
	} while (0);

static struct ws_connection *get_client_by_cid(ws_cli_conn_t cid)
{
	pthread_mutex_lock(&mutex);
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (client_socks[i].client_id == cid)
		{
			pthread_mutex_unlock(&mutex);
			return &client_socks[i];
		}
	}
	pthread_mutex_unlock(&mutex);
	return NULL;
}

static void close_socket(int fd)
{
#ifndef _WIN32
	shutdown(fd, SHUT_RDWR);
	close(fd);
#else
	closesocket(fd);
#endif
}

static uint64_t cid_generator = 1;
static pthread_mutex_t cid_mutex = PTHREAD_MUTEX_INITIALIZER;

static uint64_t get_next_cid()
{
	uint64_t next_cid;
	pthread_mutex_lock(&cid_mutex);
	next_cid = cid_generator++;
	pthread_mutex_unlock(&cid_mutex);
	return next_cid;
}

static int get_client_state(struct ws_connection *client)
{
	int state;
	if (!CLIENT_VALID(client))
		return (-1);
	pthread_mutex_lock(&client->mtx_state);
	state = client->state;
	pthread_mutex_unlock(&client->mtx_state);
	return (state);
}

static int set_client_state(struct ws_connection *client, int state)
{
	if (!CLIENT_VALID(client))
		return (-1);
	if (state < 0 || state > 3)
		return (-1);
	pthread_mutex_lock(&client->mtx_state);
	client->state = state;
	pthread_mutex_unlock(&client->mtx_state);
	return (0);
}

static ssize_t send_all(
	struct ws_connection *client, const void *buf, size_t len, int flags)
{
	const char *p;
	ssize_t ret = 0;
	ssize_t r;

	if (!CLIENT_VALID(client))
		return (-1);

	p = buf;
	pthread_mutex_lock(&client->mtx_snd);
	while (len)
	{
		r = send(client->client_sock, p, len, flags);
		if (r == -1)
		{
			pthread_mutex_unlock(&client->mtx_snd);
			return (-1);
		}
		p   += r;
		len -= r;
		ret += r;
	}
	pthread_mutex_unlock(&client->mtx_snd);
	return (ret);
}

static void close_client(struct ws_connection *client, int lock)
{
	if (!CLIENT_VALID(client))
		return;

	set_client_state(client, WS_STATE_CLOSED);
	close_socket(client->client_sock);

	if (lock)
		pthread_mutex_lock(&mutex);
	client->client_sock = -1;
	pthread_cond_destroy(&client->cnd_state_close);
	pthread_mutex_destroy(&client->mtx_state);
	pthread_mutex_destroy(&client->mtx_snd);
	pthread_mutex_destroy(&client->mtx_ping);
	if (lock)
		pthread_mutex_unlock(&mutex);
}

static void *close_timeout(void *p)
{
	struct ws_connection *conn = p;
	struct timespec ts;
	int state;

	pthread_mutex_lock(&conn->mtx_state);
	clock_gettime(CLOCK_REALTIME, &ts);
	ts.tv_nsec += MS_TO_NS(TIMEOUT_MS);

	while (ts.tv_nsec >= 1000000000)
	{
		ts.tv_sec++;
		ts.tv_nsec -= 1000000000;
	}

	while (conn->state != WS_STATE_CLOSED &&
		   pthread_cond_timedwait(&conn->cnd_state_close, &conn->mtx_state, &ts) != ETIMEDOUT)
		;

	state = conn->state;
	pthread_mutex_unlock(&conn->mtx_state);

	if (state == WS_STATE_CLOSED)
		goto quit;

	DEBUG("Timer expired, closing client %d\n", conn->client_sock);
	close_client(conn, 1);
quit:
	return (NULL);
}

static int start_close_timeout(struct ws_connection *client)
{
	if (!CLIENT_VALID(client))
		return (-1);

	pthread_mutex_lock(&client->mtx_state);
	if (client->state != WS_STATE_OPEN)
		goto out;

	client->state = WS_STATE_CLOSING;

	if (pthread_create(&client->thrd_tout, NULL, close_timeout, client))
	{
		pthread_mutex_unlock(&client->mtx_state);
		panic("Unable to create timeout thread\n");
	}
	client->close_thrd = true;
out:
	pthread_mutex_unlock(&client->mtx_state);
	return (0);
}

static void set_client_address(struct ws_connection *client)
{
	struct sockaddr_storage addr;
	socklen_t hlen = sizeof(addr);

	if (!CLIENT_VALID(client))
		return;

	memset(client->ip,   0, sizeof(client->ip));
	memset(client->port, 0, sizeof(client->port));

	if (getpeername(client->client_sock, (struct sockaddr *)&addr, &hlen) < 0)
		return;

	getnameinfo((struct sockaddr *)&addr, hlen,
		client->ip,   sizeof(client->ip),
		client->port, sizeof(client->port),
		NI_NUMERICHOST|NI_NUMERICSERV);
}

char *ws_getaddress(ws_cli_conn_t client)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return (NULL);

	return (cli->ip);
}

char *ws_getport(ws_cli_conn_t client)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return (NULL);

	return (cli->port);
}

static int ws_sendframe_internal(struct ws_connection *client, const char *msg,
	uint64_t size, int type, uint16_t port)
{
	unsigned char *response;
	unsigned char frame[10];
	uint8_t idx_first_rData;
	struct ws_connection *cli;
	int idx_response;
	ssize_t send_ret;
	uint64_t length;
	ssize_t output;
	uint64_t i;

	if (client)
	{
		if (port != 0)
			return (-1);
	}
	else
	{
		if (port == 0)
			return (-1);
	}

	frame[0] = (WS_FIN | type);
	length = (uint64_t)size;

	if (length <= 125)
	{
		frame[1] = length & 0x7F;
		idx_first_rData = 2;
	}
	else if (length >= 126 && length <= 65535)
	{
		frame[1] = 126;
		frame[2] = (length >> 8) & 255;
		frame[3] = length & 255;
		idx_first_rData = 4;
	}
	else
	{
		frame[1] = 127;
		frame[2] = (unsigned char)((length >> 56) & 255);
		frame[3] = (unsigned char)((length >> 48) & 255);
		frame[4] = (unsigned char)((length >> 40) & 255);
		frame[5] = (unsigned char)((length >> 32) & 255);
		frame[6] = (unsigned char)((length >> 24) & 255);
		frame[7] = (unsigned char)((length >> 16) & 255);
		frame[8] = (unsigned char)((length >> 8) & 255);
		frame[9] = (unsigned char)(length & 255);
		idx_first_rData = 10;
	}

	idx_response = 0;
	response = malloc(sizeof(unsigned char) * (idx_first_rData + length + 1));
	if (!response)
		return (-1);

	for (i = 0; i < idx_first_rData; i++)
	{
		response[i] = frame[i];
		idx_response++;
	}

	for (i = 0; i < length; i++)
	{
		response[idx_response] = msg[i];
		idx_response++;
	}

	response[idx_response] = '\0';

	output = 0;
	if (client && port == 0)
	{
		output = SEND(client, response, idx_response);
		goto skip_broadcast;
	}

	pthread_mutex_lock(&mutex);
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		cli = &client_socks[i];
		if ((cli->client_sock > -1) &&
			get_client_state(cli) == WS_STATE_OPEN &&
			(cli->ws_srv.port == port))
		{
			if ((send_ret = SEND(cli, response, idx_response)) != -1)
				output += send_ret;
			else
			{
				output = -1;
				break;
			}
		}
	}
	pthread_mutex_unlock(&mutex);

skip_broadcast:
	free(response);
	return ((int)output);
}

int ws_sendframe(ws_cli_conn_t client, const char *msg, uint64_t size, int type)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return (-1);
	return ws_sendframe_internal(cli, msg, size, type, 0);
}

int ws_sendframe_bcast(uint16_t port, const char *msg, uint64_t size, int type)
{
	return ws_sendframe_internal(NULL, msg, size, type, port);
}

static inline int32_t pong_msg_to_int32(uint8_t *msg)
{
	return (msg[3] << 0) | (msg[2] << 8) | (msg[1] << 16) | (msg[0] << 24);
}

static inline void int32_to_ping_msg(int32_t ping_id, uint8_t *msg)
{
	msg[0] = (ping_id >> 24);
	msg[1] = (ping_id >> 16);
	msg[2] = (ping_id >>  8);
	msg[3] = (ping_id >>  0);
}

static void send_ping_close(struct ws_connection *cli, int threshold, int lock)
{
	uint8_t ping_msg[4];
	if (!CLIENT_VALID(cli) || get_client_state(cli) != WS_STATE_OPEN)
		return;

	pthread_mutex_lock(&cli->mtx_ping);
	cli->current_ping_id++;
	int32_to_ping_msg(cli->current_ping_id, ping_msg);
	ws_sendframe_internal(cli, (const char*)ping_msg, sizeof(ping_msg), WS_FR_OP_PING, 0);
	if ((cli->current_ping_id - cli->last_pong_id) > threshold) {
		DEBUG("Closing, reason: many unanswered PINGs\n");
		close_client(cli, lock);
	}
	pthread_mutex_unlock(&cli->mtx_ping);
}

void ws_ping(ws_cli_conn_t client, int threshold)
{
	struct ws_connection *cli = get_client_by_cid(client);
	int i;

	if (threshold <= 0)
		return;

	if (cli)
		send_ping_close(cli, threshold, 1);
	else
	{
		pthread_mutex_lock(&mutex);
		for (i = 0; i < MAX_CLIENTS; i++)
			send_ping_close(&client_socks[i], threshold, 0);
		pthread_mutex_unlock(&mutex);
	}
}

int ws_sendframe_txt(ws_cli_conn_t client, const char *msg)
{
	return ws_sendframe(client, msg, (uint64_t)strlen(msg), WS_FR_OP_TXT);
}

int ws_sendframe_txt_bcast(uint16_t port, const char *msg)
{
	return ws_sendframe_bcast(port, msg, (uint64_t)strlen(msg), WS_FR_OP_TXT);
}

int ws_sendframe_bin(ws_cli_conn_t client, const char *msg, uint64_t size)
{
	return ws_sendframe(client, msg, size, WS_FR_OP_BIN);
}

int ws_sendframe_bin_bcast(uint16_t port, const char *msg, uint64_t size)
{
	return ws_sendframe_bcast(port, msg, size, WS_FR_OP_BIN);
}

int ws_get_state(ws_cli_conn_t client)
{
	struct ws_connection *cli = get_client_by_cid(client);
	if (!CLIENT_VALID(cli))
		return -1;
	return (get_client_state(cli));
}

int ws_close_client(ws_cli_conn_t client)
{
	struct ws_connection *cli = get_client_by_cid(client);
	unsigned char clse_code[2];
	int cc;

	if (!CLIENT_VALID(cli) || cli->client_sock == -1)
		return (-1);

	cc = WS_CLSE_NORMAL;
	clse_code[0] = (cc >> 8);
	clse_code[1] = (cc & 0xFF);
	if (ws_sendframe(client, (const char *)clse_code, sizeof(char) * 2, WS_FR_OP_CLSE) < 0)
	{
		DEBUG("An error has occurred while sending closing frame!\n");
		return (-1);
	}

	start_close_timeout(cli);
	return (0);
}

static inline int is_control_frame(int frame)
{
	return (frame == WS_FR_OP_CLSE || frame == WS_FR_OP_PING || frame == WS_FR_OP_PONG);
}

static inline int is_valid_frame(int opcode)
{
	return (opcode == WS_FR_OP_TXT  || opcode == WS_FR_OP_BIN  ||
			opcode == WS_FR_OP_CONT || opcode == WS_FR_OP_PING ||
			opcode == WS_FR_OP_PONG || opcode == WS_FR_OP_CLSE);
}

static int do_handshake(struct ws_frame_data *wfd)
{
	char *response;
	char *p;
	ssize_t n;

	if ((n = RECV(wfd->client, wfd->frm, sizeof(wfd->frm) - 1)) < 0)
		return (-1);

	p = strstr((const char *)wfd->frm, "\r\n\r\n");
	if (p == NULL)
	{
		DEBUG("An empty line with \\r\\n was expected!\n");
		return (-1);
	}
	wfd->amt_read = n;
	wfd->cur_pos = (size_t)((ptrdiff_t)(p - (char *)wfd->frm)) + 4;

	if (get_handshake_response((char *)wfd->frm, &response) < 0)
	{
		DEBUG("Cannot get handshake response\n");
		return (-1);
	}

	if (SEND(wfd->client, response, strlen(response)) < 0)
	{
		free(response);
		DEBUG("As error has occurred while handshaking!\n");
		return (-1);
	}

	set_client_state(wfd->client, WS_STATE_OPEN);
	wfd->client->ws_srv.evs.onopen(wfd->client->client_id);
	free(response);
	return (0);
}

static int do_close(struct ws_frame_data *wfd, int close_code)
{
	int cc;
	if (close_code != -1)
	{
		cc = close_code;
		goto custom_close;
	}

	if (wfd->frame_size == 0 || wfd->frame_size > 2)
		goto send;

	if (wfd->frame_size == 1)
		cc = wfd->msg_ctrl[0];
	else
		cc = ((int)wfd->msg_ctrl[0]) << 8 | wfd->msg_ctrl[1];

	if ((cc < 1000 || cc > 1003) && (cc < 1007 || cc > 1011) && (cc < 3000 || cc > 4999))
	{
		cc = WS_CLSE_PROTERR;
	custom_close:
		wfd->msg_ctrl[0] = (cc >> 8);
		wfd->msg_ctrl[1] = (cc & 0xFF);
		if (ws_sendframe(wfd->client->client_id, (const char *)wfd->msg_ctrl, sizeof(char) * 2, WS_FR_OP_CLSE) < 0)
		{
			DEBUG("An error has occurred while sending closing frame!\n");
			return (-1);
		}
		return (0);
	}

send:
	if (ws_sendframe(wfd->client->client_id, (const char *)wfd->msg_ctrl, wfd->frame_size, WS_FR_OP_CLSE) < 0)
	{
		DEBUG("An error has occurred while sending closing frame!\n");
		return (-1);
	}
	return (0);
}

static int do_pong(struct ws_frame_data *wfd, uint64_t frame_size)
{
	if (ws_sendframe(wfd->client->client_id, (const char *)wfd->msg_ctrl, frame_size, WS_FR_OP_PONG) < 0)
	{
		wfd->error = 1;
		DEBUG("An error has occurred while ponging!\n");
		return (-1);
	}
	return (0);
}

static inline int next_byte(struct ws_frame_data *wfd)
{
	ssize_t n;
	if (wfd->cur_pos == 0 || wfd->cur_pos == wfd->amt_read)
	{
		if ((n = RECV(wfd->client, wfd->frm, sizeof(wfd->frm))) <= 0)
		{
			wfd->error = 1;
			DEBUG("An error has occurred while trying to read next byte\n");
			return (-1);
		}
		wfd->amt_read = (size_t)n;
		wfd->cur_pos = 0;
	}
	return (wfd->frm[wfd->cur_pos++]);
}

static int skip_frame(struct ws_frame_data *wfd, uint64_t frame_size)
{
	uint64_t i;
	for (i = 0; i < frame_size; i++)
	{
		if (next_byte(wfd) == -1)
		{
			wfd->error = 1;
			return (-1);
		}
	}
	return (0);
}

struct frame_state_data
{
	unsigned char *msg_data;
	unsigned char *msg_ctrl;
	uint8_t masks_data[4];
	uint8_t masks_ctrl[4];
	uint64_t msg_idx_data;
	uint64_t msg_idx_ctrl;
	uint64_t frame_length;
	uint64_t frame_size;
	int32_t pong_id;
	uint8_t opcode;
	uint8_t is_fin;
	uint8_t mask;
	int cur_byte;
};

static int handle_pong_frame(struct ws_frame_data *wfd, struct frame_state_data *fsd)
{
	fsd->is_fin = 0;
	if (fsd->frame_size != sizeof(wfd->client->last_pong_id))
		return (0);

	pthread_mutex_lock(&wfd->client->mtx_ping);
	fsd->pong_id = pong_msg_to_int32(fsd->msg_ctrl);
	if (fsd->pong_id < 0 || fsd->pong_id > wfd->client->current_ping_id)
	{
		pthread_mutex_unlock(&wfd->client->mtx_ping);
		return (0);
	}
	wfd->client->last_pong_id = fsd->pong_id;
	pthread_mutex_unlock(&wfd->client->mtx_ping);
	return (0);
}

static int handle_ping_frame(struct ws_frame_data *wfd, struct frame_state_data *fsd)
{
	if (do_pong(wfd, fsd->frame_size) < 0)
		return (-1);
	fsd->is_fin = 0;
	return (0);
}

static int handle_close_frame(struct ws_frame_data *wfd, struct frame_state_data *fsd)
{
	wfd->frame_size = fsd->frame_size;
	wfd->frame_type = WS_FR_OP_CLSE;
	free(fsd->msg_data);
	return (0);
}

static int read_single_frame(struct ws_frame_data *wfd, struct frame_state_data *fsd)
{
	uint64_t *frame_size;
	unsigned char *tmp;
	unsigned char *msg;
	uint64_t *msg_idx;
	uint8_t *masks;
	int cur_byte;
	uint64_t i;

	if (is_control_frame(fsd->opcode)) {
		frame_size = &fsd->frame_size;
		msg_idx = &fsd->msg_idx_ctrl;
		masks   = fsd->masks_ctrl;
		msg     = fsd->msg_ctrl;
	}
	else {
		frame_size = &wfd->frame_size;
		msg_idx = &fsd->msg_idx_data;
		masks   = fsd->masks_data;
		msg     = fsd->msg_data;
	}

	if (fsd->frame_length == 126)
		fsd->frame_length = (((uint64_t)next_byte(wfd)) << 8) | next_byte(wfd);
	else if (fsd->frame_length == 127)
	{
		fsd->frame_length =
			(((uint64_t)next_byte(wfd)) << 56) |
			(((uint64_t)next_byte(wfd)) << 48) |
			(((uint64_t)next_byte(wfd)) << 40) |
			(((uint64_t)next_byte(wfd)) << 32) |
			(((uint64_t)next_byte(wfd)) << 24) |
			(((uint64_t)next_byte(wfd)) << 16) |
			(((uint64_t)next_byte(wfd)) << 8)  |
			(((uint64_t)next_byte(wfd)));
	}

	*frame_size += fsd->frame_length;

	if (*frame_size > MAX_FRAME_LENGTH)
	{
		wfd->error = 1;
		return (-1);
	}

	masks[0] = next_byte(wfd);
	masks[1] = next_byte(wfd);
	masks[2] = next_byte(wfd);
	masks[3] = next_byte(wfd);

	if (wfd->error)
		return (-1);

	if (fsd->frame_length > 0)
	{
		if (!is_control_frame(fsd->opcode))
		{
			tmp = realloc(msg, *msg_idx + fsd->frame_length + fsd->is_fin);
			if (!tmp)
			{
				wfd->error = 1;
				return (-1);
			}
			msg = tmp;
			fsd->msg_data = msg;
		}

		for (i = 0; i < fsd->frame_length; i++, (*msg_idx)++)
		{
			cur_byte = next_byte(wfd);
			if (cur_byte == -1)
				return (-1);
			msg[*msg_idx] = cur_byte ^ masks[i % 4];
		}
	}

	if (fsd->is_fin && *frame_size > 0)
	{
		if (!fsd->frame_length && !is_control_frame(fsd->opcode))
		{
			tmp = realloc(msg, *msg_idx + 1);
			if (!tmp)
			{
				wfd->error = 1;
				return (-1);
			}
			msg = tmp;
			fsd->msg_data = msg;
		}
		msg[*msg_idx] = '\0';
	}

	return (0);
}

static int next_complete_frame(struct ws_frame_data *wfd)
{
	struct frame_state_data fsd = {0};
	fsd.msg_data = NULL;
	fsd.msg_ctrl = wfd->msg_ctrl;

	wfd->frame_size =  0;
	wfd->frame_type = -1;
	wfd->msg = NULL;

	do
	{
		fsd.cur_byte = next_byte(wfd);
		if (fsd.cur_byte == -1)
			return (-1);

		fsd.is_fin = (fsd.cur_byte & 0xFF) >> WS_FIN_SHIFT;
		fsd.opcode = (fsd.cur_byte & 0xF);

		if (fsd.cur_byte & 0x70)
		{
			wfd->error = 1;
			break;
		}

		if ((wfd->frame_type == -1 && fsd.opcode == WS_FR_OP_CONT) ||
			(wfd->frame_type != -1 && !is_control_frame(fsd.opcode) && fsd.opcode != WS_FR_OP_CONT))
		{
			wfd->error = 1;
			break;
		}

		if (!is_valid_frame(fsd.opcode))
		{
			wfd->frame_type = fsd.opcode;
			wfd->error = 1;
			break;
		}

		if (get_client_state(wfd->client) == WS_STATE_CLOSING && fsd.opcode != WS_FR_OP_CLSE)
		{
			wfd->error = 1;
			break;
		}

		if (fsd.opcode != WS_FR_OP_CONT && !is_control_frame(fsd.opcode))
			wfd->frame_type = fsd.opcode;

		fsd.mask         = next_byte(wfd);
		fsd.frame_length = fsd.mask & 0x7F;
		fsd.frame_size   = 0;
		fsd.msg_idx_ctrl = 0;

		if (is_control_frame(fsd.opcode) && (!fsd.is_fin || fsd.frame_length > 125))
		{
			wfd->error = 1;
			break;
		}

		if (read_single_frame(wfd, &fsd) < 0)
			break;

		switch (fsd.opcode) {
			case WS_FR_OP_CONT:
			case WS_FR_OP_TXT:
				break;
			case WS_FR_OP_PONG:
				handle_pong_frame(wfd, &fsd);
				goto next_it;
				break;
			case WS_FR_OP_PING:
				if (handle_ping_frame(wfd, &fsd) < 0)
					goto done;
				break;
			case WS_FR_OP_CLSE:
				if (handle_close_frame(wfd, &fsd) < 0)
					goto done;
				return (0);
				break;
		}

next_it:;
	} while (!fsd.is_fin && !wfd->error);

done:
	if (wfd->error)
	{
		free(fsd.msg_data);
		wfd->msg = NULL;
		return (-1);
	}

	wfd->msg = fsd.msg_data;
	return (0);
}

static void *ws_establishconnection(void *vclient)
{
	struct ws_frame_data wfd;
	struct ws_connection *client = vclient;
	int clse_thrd;

	memset(&wfd, 0, sizeof(wfd));
	wfd.client = client;

	if (do_handshake(&wfd) < 0)
		goto closed;

	while (next_complete_frame(&wfd) >= 0)
	{
		if ((wfd.frame_type == WS_FR_OP_TXT || wfd.frame_type == WS_FR_OP_BIN) && !wfd.error)
		{
			client->ws_srv.evs.onmessage(client->client_id, wfd.msg, wfd.frame_size, wfd.frame_type);
		}
		else if (wfd.frame_type == WS_FR_OP_CLSE && !wfd.error)
		{
			if (get_client_state(client) != WS_STATE_CLOSING)
			{
				set_client_state(client, WS_STATE_CLOSING);
				do_close(&wfd, -1);
			}
			free(wfd.msg);
			break;
		}
		free(wfd.msg);
	}

	client->ws_srv.evs.onclose(client->client_id);

closed:
	clse_thrd = client->close_thrd;
	if (clse_thrd)
	{
		pthread_cond_signal(&client->cnd_state_close);
		pthread_join(client->thrd_tout, NULL);
	}

	if (get_client_state(client) != WS_STATE_CLOSED) {
		close_client(client, 1);
	}

	return (vclient);
}

struct ws_accept_params
{
	int sock;
	struct ws_server ws_srv;
};

static void *ws_accept(void *data)
{
	struct ws_accept_params *ws_prm = data;
	struct sockaddr_storage sa;
	pthread_t client_thread;
	struct timeval time;
	socklen_t salen = sizeof(sa);
	int new_sock;
	int sock = ws_prm->sock;
	int i;

	while (1)
	{
		new_sock = accept(sock, (struct sockaddr *)&sa, &salen);
		if (new_sock < 0)
			panic("Error on accepting connections..");

		if (timeout)
		{
			time.tv_sec = timeout / 1000;
			time.tv_usec = (timeout % 1000) * 1000;
			setsockopt(new_sock, SOL_SOCKET, SO_SNDTIMEO, (const char*)&time, sizeof(struct timeval));
		}

		pthread_mutex_lock(&mutex);
		for (i = 0; i < MAX_CLIENTS; i++)
		{
			if (client_socks[i].client_sock == -1)
			{
				memcpy(&client_socks[i].ws_srv, &ws_prm->ws_srv, sizeof(struct ws_server));
				client_socks[i].client_sock  = new_sock;
				client_socks[i].state        = WS_STATE_CONNECTING;
				client_socks[i].close_thrd   = false;
				client_socks[i].last_pong_id = -1;
				client_socks[i].current_ping_id = -1;
				client_socks[i].client_id = get_next_cid();
				set_client_address(&client_socks[i]);

				if (pthread_mutex_init(&client_socks[i].mtx_state, NULL)) panic("Error on allocating close mutex");
				if (pthread_cond_init(&client_socks[i].cnd_state_close, NULL)) panic("Error on allocating condition var\n");
				if (pthread_mutex_init(&client_socks[i].mtx_snd, NULL)) panic("Error on allocating send mutex");
				if (pthread_mutex_init(&client_socks[i].mtx_ping, NULL)) panic("Error on allocating ping/pong mutex");
				break;
			}
		}
		pthread_mutex_unlock(&mutex);

		if (i != MAX_CLIENTS)
		{
			if (pthread_create(&client_thread, NULL, ws_establishconnection, &client_socks[i]))
				panic("Could not create the client thread!");
			pthread_detach(client_thread);
		}
		else
			close_socket(new_sock);
	}

	free(data);
	return (data);
}

static int do_bind_socket(struct ws_server *ws_srv)
{
	struct addrinfo hints, *results, *try;
	char port[8] = {0};
	int reuse = 1;
	int sock;

	memset(&hints, 0, sizeof(struct addrinfo));
	hints.ai_flags = AI_PASSIVE;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	snprintf(port, sizeof port - 1, "%d", ws_srv->port);

	if (getaddrinfo(ws_srv->host, port, &hints, &results) != 0)
		panic("getaddrinfo() failed");

	for (try = results; try != NULL; try = try->ai_next)
	{
		if ((sock = socket(try->ai_family, try->ai_socktype, try->ai_protocol)) < 0)
			continue;

		if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse)) < 0)
			panic("setsockopt(SO_REUSEADDR) failed");

		if (bind(sock, try->ai_addr, try->ai_addrlen) < 0)
			panic("Bind failed");

		break;
	}

	freeaddrinfo(results);
	if (try == NULL)
		panic("couldn't find a port to bind to");

	return (sock);
}

int ws_socket(struct ws_server *ws_srv)
{
	struct ws_accept_params *ws_prm;
	pthread_t accept_thread;
	int sock;

	timeout = ws_srv->timeout_ms;
	((void)skip_frame);

	ws_prm = malloc(sizeof(*ws_prm));
	if (!ws_prm)
		panic("Unable to allocate ws parameters, out of memory!\n");

	memcpy(&ws_prm->ws_srv, ws_srv, sizeof(*ws_srv));

#ifdef _WIN32
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
		panic("WSAStartup failed!");
	setvbuf(stdout, NULL, _IONBF, 0);
#endif

	sock = do_bind_socket(ws_srv);
	if (listen(sock, MAX_CLIENTS) < 0)
		panic("Unable to listen!\n");

	printf("Waiting for incoming connections...\n");
	memset(client_socks, -1, sizeof(client_socks));
	ws_prm->sock = sock;

	if (!ws_srv->thread_loop)
		ws_accept(ws_prm);
	else
	{
		if (pthread_create(&accept_thread, NULL, ws_accept, (void *)ws_prm))
			panic("Could not create the client thread!");
		pthread_detach(accept_thread);
	}

	return (0);
}
