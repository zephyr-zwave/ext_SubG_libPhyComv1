# Copyright 2018 Oticon A/S
# Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
# SPDX-License-Identifier: Apache-2.0

BSIM_BASE_PATH?=$(abspath ../ )
include ${BSIM_BASE_PATH}/common/pre.make.inc

SRCS:=$(shell ls src/*.c)

INCLUDES:= -I${libUtilv1_COMP_PATH}/src/ \
           -I${libPhyComv1_COMP_PATH}/src/

LIB_NAME:=libSubGPhyComv1
A_LIBS:=
A_LIBS32:=
SO_LIBS:=
DEBUG:=-g
OPT:=-O2
ARCH:=
WARNINGS:=-Wall -pedantic -Wno-unused-result 
COVERAGE:=
CFLAGS:=${ARCH} ${DEBUG} ${OPT} ${WARNINGS} -MMD -MP -std=c99  -fPIC ${INCLUDES}
LDFLAGS:=${ARCH} ${COVERAGE}
CPPFLAGS:= -D_XOPEN_SOURCE=700

include ${BSIM_BASE_PATH}/common/make.lib_soeta64et32.inc
