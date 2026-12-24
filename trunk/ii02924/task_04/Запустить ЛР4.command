#!/bin/sh
cd "$(dirname "$0")" || exit 1
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

python3 launch.py
result=$?
if [ "$result" -ne 0 ]; then
    printf '\nПроверьте установку CMake, Python 3 и инструментов командной строки Xcode.\n'
fi
exit "$result"
