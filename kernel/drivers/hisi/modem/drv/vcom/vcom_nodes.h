/*
 * Copyright (C) Huawei Technologies Co., Ltd. 2012-2015. All rights reserved.
 * foss@huawei.com
 *
 * If distributed as part of the Linux kernel, the following license terms
 * apply:
 *
 * * This program is free software; you can redistribute it and/or modify
 * * it under the terms of the GNU General Public License version 2 and
 * * only version 2 as published by the Free Software Foundation.
 * *
 * * This program is distributed in the hope that it will be useful,
 * * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * * GNU General Public License for more details.
 * *
 * * You should have received a copy of the GNU General Public License
 * * along with this program; if not, write to the Free Software
 * * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA
 *
 * Otherwise, the following license terms apply:
 *
 * * Redistribution and use in source and binary forms, with or without
 * * modification, are permitted provided that the following conditions
 * * are met:
 * * 1) Redistributions of source code must retain the above copyright
 * *    notice, this list of conditions and the following disclaimer.
 * * 2) Redistributions in binary form must reproduce the above copyright
 * *    notice, this list of conditions and the following disclaimer in the
 * *    documentation and/or other materials provided with the distribution.
 * * 3) Neither the name of Huawei nor the names of its contributors may
 * *    be used to endorse or promote products derived from this software
 * *    without specific prior written permission.
 *
 * * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef __VCOM_NODES_H__
#define __VCOM_NODES_H__
#include <product_config.h>
#include <mdrv_vcom.h>

#define VCOM_MEXMSGLEN   (16384)
#define VCOM_SYNCCOM     0
#define VCOM_ASYNCOM     1
#define VCOM_THROUGH     2
#define VCOM_BINDPID     3
#define VCOM_HOTPLUG     4

#define VCOM_TYPE_PROC      0xa
#define VCOM_TYPE_VIRTUAL   0x5
#define VCOM_TYPE_AGENT     0x7

#define VCOM_STREAM  0xab
#define VCOM_MSGPKT  0x55
#define VCOM_DEBUG_CLOSE    0xcb
#ifdef CONFIG_DEBUG_PORT
#define VCOM_DEBUG_PORT    0
#else
#define VCOM_DEBUG_PORT    VCOM_DEBUG_CLOSE
#endif
struct com_name_id_map_s {
    char* name;
    enum com_id_e id;
    unsigned int type;
    unsigned int flag;
    unsigned int format;
    unsigned int bufsize;
    unsigned int closed;
};

struct bastet_modem_rab_id {
    uint16_t modem_id;
    uint16_t rab_id;
};

static const struct com_name_id_map_s com_name_id_map[] = {
    {"appvcom",com_id_appvcom_0,     VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 1),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 2),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 3),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {com_map(appvcom, 4),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 5),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 6),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 7),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {com_map(appvcom, 8),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 9),           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 20480, 0},
    {com_map(appvcom, 10),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 11),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 12),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 13),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 14),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 15),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 16),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 17),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 18),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 19),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 20),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 21),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 22),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 23),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {com_map(appvcom, 24),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 25),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 26),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 27),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 28),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 29),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 30),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 31),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 32),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 33),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 34),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {com_map(appvcom, 35),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 36),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 37),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 38),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 39),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 40),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 41),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 42),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 43),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 44),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 45),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 46),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 47),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 48),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 49),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 50),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 51),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 52),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcomERRLOG", com_id_appvcom_53, VCOM_TYPE_VIRTUAL,VCOM_SYNCCOM, VCOM_STREAM, 131072, 0},
    {"appvcomTLLOG", com_id_appvcom_54, VCOM_TYPE_VIRTUAL,VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcomLOG", com_id_appvcom_55, VCOM_TYPE_VIRTUAL,VCOM_SYNCCOM, VCOM_STREAM, 2097152, 0},
    {"appvcomLOG1", com_id_appvcom_56, VCOM_TYPE_VIRTUAL,VCOM_SYNCCOM, VCOM_STREAM, 2097152, 0},
    {com_map(appvcom, 57),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 58),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 59),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 60),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 61),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 62),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {com_map(appvcom, 63),          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"nmctrlvcom",com_id_nmctrlvcom, VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_MSGPKT, 4096, 0},
    {"bastet_modem",com_id_bastet,   VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_MSGPKT, 4096, 0},
    {"bastet_modem_io",com_id_bastet_io,   0,  VCOM_ASYNCOM, VCOM_MSGPKT, 4096, 0},
    {"simhotplug0",   com_id_simhotplug_1,     VCOM_TYPE_VIRTUAL,  VCOM_HOTPLUG, VCOM_STREAM, 4096, 0},
    {"modemstatus", com_id_modemstatus,VCOM_TYPE_PROC,   VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"modemstatus", com_id_modemstatus_w,0,   VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"getslice", com_id_getslice,    VCOM_TYPE_PROC,     VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"getslice", com_id_getslice_w,    0,     VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"portcfg",  com_id_portcfg_r,   VCOM_TYPE_PROC,     VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"portcfg",  com_id_portcfg_w,   0,                  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"act",  com_id_act,             VCOM_TYPE_VIRTUAL,  VCOM_THROUGH, VCOM_MSGPKT, 4096, 0},
    {"bind_pid",  bind_pid,          VCOM_TYPE_PROC,     VCOM_BINDPID, VCOM_STREAM, 4096, 0},
    {"rnic", com_id_rnic, 0, VCOM_SYNCCOM, VCOM_STREAM, 0, 0}
};

#endif
