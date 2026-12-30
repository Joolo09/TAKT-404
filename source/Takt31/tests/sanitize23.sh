#!/bin/sh
exec cc "$@" -O1 -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie
