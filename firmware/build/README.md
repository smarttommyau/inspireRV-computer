# Firmware Build Output

The Manager_tool writes the selected generated project's firmware image to
[`output.bin`](./output.bin) when **Build generated project** finishes
successfully. For template projects, this is the template image; for No
template projects, it is the selected module image. The manager replaces this
file only after the build and copy complete. Other standalone module images,
if selected, remain in their generated project directories and are not merged
into this output.