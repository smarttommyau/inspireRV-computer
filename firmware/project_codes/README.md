# Generated Projects

Manager_tool writes each generated firmware project to a child directory here.
It preserves existing projects by default; replacement requires explicit
confirmation in the browser. Generated projects include
the selected template (if any), module sources, and the required driver
directories; run `make` inside a generated project to build it. In No template
mode, exactly one firmware-capable module is the project target. The
Manager_tool browser can also build the selected project and copy its Intel HEX
image to `firmware/build/<project-name>/output.hex`.