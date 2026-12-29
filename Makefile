# Copyright (c) 2026 Tony Atkins
#
# MIT License
#
# Host off plugin Makefile
#
# Usage:
#   make

PLUGIN_NAME := user/host-off
PLUGIN_SRC := src/host_off_main.c
PLUGIN_TYPE := USER

BUILD_DIR := build
ORA_DIR := ../../../firmware/ora
PLUGIN_MK := $(ORA_DIR)/plugin.mk

.PHONY: help all plugin clean distclean

all: plugin

plugin:
	@echo "Building $(PLUGIN_NAME) plugin in $@..."
	@mkdir -p $(BUILD_DIR)
	@$(MAKE) -f $(PLUGIN_MK) \
		SRC=$(CURDIR)/$(PLUGIN_SRC) \
		BUILD_DIR=$(CURDIR)/$(BUILD_DIR) \
		ORA_INCLUDE=$(CURDIR)/$(ORA_DIR) \
		PLUGIN_TYPE=$(PLUGIN_TYPE)


clean:
	@echo "Cleaning all build artifacts..."
	@rm -fr $(BUILD_DIR)

distclean: clean

help:
	@echo "Usage:"
	@echo "  make            - build plugin"
	@echo "  make distclean  - remove all build artifacts"
