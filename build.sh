#!/bin/sh

if [ ! -d "bin" ]; then
    mkdir bin
fi
gcc -o bin/shell shell.c
gcc -o bin/process_context_switch_time process_context_switch_time.c
gcc -o bin/thread_context_switch_time thread_context_switch_time.c
