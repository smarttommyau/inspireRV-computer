# Firmware Build Output

The Manager_tool writes each generated project's firmware image to
`<project-name>/output.hex` here when **Build generated project** finishes
successfully. For template projects, this is the template image; for No
template projects, it is the selected module image. The manager replaces that
project's output only after the build and copy complete. Other standalone
module images, if selected, remain in their generated project directories and
are not merged into this output.