#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Resource xml generator
# Author: Martin Owens <doctormo@geek-2.com>
# Licensed under GPL version 3 or any later version.

import glob
import os
import sys

from collections import defaultdict

PREFIX = '/org/inkscape/'

SCRIPT = os.path.abspath(os.path.dirname(__file__))
PATH = os.path.abspath(os.path.join(SCRIPT, '..', 'share'))

if len(sys.argv) == 2:
    PATH = os.path.abspath(sys.argv[-1])

if not os.path.isdir(PATH):
    sys.stderr.write(f"Couldn't find share path: '{PATH}'")
    sys.exit(1)

WHAT = [
    # Path to the resources, fnmatch, xml attributes
    ('ui', "*.ui", {"preprocess": "xml-stripblanks", "compressed": "true"}),
    ('ui', "*.glade", {"preprocess": "xml-stripblanks", "compressed": "true"}),
    ('extensions', '*.inx', {"preprocess": "xml-stripblanks", "compressed": "true"}),
]

if __name__ == '__main__':
    output = "\n"
    for path, pattern, attrs in WHAT:
        fullpath = os.path.join(PATH, path)
        if not os.path.isdir(fullpath):
            sys.stderr.write(f"Can't find resource path: {path}\n")
            sys.exit(1)

        att = ""
        for key, val in attrs.items():
            att += f" {key}=\"{val}\""

        for root, subdirs, files in os.walk(fullpath):
            for file in files:
                if glob.fnmatch.fnmatch(file, pattern):
                    internal_name = os.path.join(path, root.replace(fullpath, '').strip('/'), file)
                    output += f"    <file{att}>{internal_name}</file>\n"

    if not output:
        sys.exit(2)

    print(f"""<?xml version="1.0" encoding="UTF-8"?>
<gresources>
  <gresource prefix="{PREFIX}">{output}  </gresource>
</gresources>""")
