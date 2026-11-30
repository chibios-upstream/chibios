PROJECT := crash
CHIBIOS := ../../../..

CONFDIR  := ./cfg/crash-posix-x86-debug
BUILDDIR := ./build/crash-posix-x86-debug
DEPDIR   := ./.dep/crash-posix-x86-debug

SBAPP_CSRC := main.c
SBAPP_UDEFS := -DSBAPP_NATIVE
SBAPP_TESTS := ./test/crash.sh

include ../common/make/app-posix-x86.mk
