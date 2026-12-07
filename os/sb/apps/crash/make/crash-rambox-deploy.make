PROJECT := crash
CHIBIOS := ../../../..

CONFDIR  := ./cfg/crash-rambox-deploy
BUILDDIR := ./build/crash-rambox-deploy
DEPDIR   := ./.dep/crash-rambox-deploy

SBAPP_CSRC := main.c
SBAPP_EXCEPTIONS_STACKSIZE := 0x400
SBAPP_UADEFS := -DCRT0_INIT_DATA=0 -DCRT0_RESERVE_HEAP=0

include ../common/make/app-arm.mk
