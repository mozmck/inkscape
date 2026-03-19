# SPDX-License-Identifier: GPL-2.0-or-later

set(cam_SRC
    cam-post-processor.cpp
    cam-svg-storage.cpp

    # Headers
    cam-job.h
    cam-machine.h
    cam-operation.h
    cam-post-processor.h
    cam-svg-storage.h
    cam-tool.h
    cam-types.h
)

add_inkscape_source("${cam_SRC}")
