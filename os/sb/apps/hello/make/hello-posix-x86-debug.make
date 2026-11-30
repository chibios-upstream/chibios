PROJECT := hello
CHIBIOS := ../../../..

CONFDIR  := ./cfg/hello-posix-x86-debug
BUILDDIR := ./build/hello-posix-x86-debug
DEPDIR   := ./.dep/hello-posix-x86-debug

SBAPP_CSRC := main.c
SBAPP_UDEFS := -DSBAPP_NATIVE
SBAPP_TESTS := ./test/hello.sh

include ../common/make/app-posix-x86.mk
