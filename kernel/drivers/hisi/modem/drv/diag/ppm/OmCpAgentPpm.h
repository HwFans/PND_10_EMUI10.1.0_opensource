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


#ifndef __OM_CP_AGENT_PPM_H__
#define __OM_CP_AGENT_PPM_H__

/*****************************************************************************
  1 其他头文件包含
*****************************************************************************/
#include <mdrv.h>
#include <mdrv_pcdev.h>
#include <mdrv_diag_system.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <bsp_reset.h>
#include <ring_buffer.h>
#include "OmCommonPpm.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#pragma pack(push)
#pragma pack(4)

/*****************************************************************************
  2 宏定义
*****************************************************************************/
#define CP_AGENT_PCDEV_CFG_BUFF_SIZE        (8*1024)
#define CP_AGENT_PCDEV_IND_BUFF_SIZE        (1024*1024)

#define CP_AGENT_RCV_BUFFER_SIZE        (100*1024)      /* 数据接收buffer大小 */
#define CP_AGENT_RCV_PKT_SIZE           (8*1024)        /* 数据接收PKT大小 */

#define PPM_CP_AGENT_DUMP_PACKET_NUM               (100)

/*******************************************************************************
  3 枚举定义
*******************************************************************************/
/* UDI设备句柄 */
enum CP_AGENT_PROT_HANDLE_ENUM
{
    CP_AGENT_IND_PORT_HANDLE      =   0,
    CP_AGENT_CFG_PORT_HANDLE      =   1,
    CP_AGENT_HANDLE_BUTT
};
typedef u32  CP_AGENT_HANDLE_ENUM_UINT32;

#define CP_AGENT_MODEM_RESET_MSG_LEN    (41)
/*****************************************************************************
  4 结构体定义
*****************************************************************************/

typedef struct PPM_PCDEV_MNTN_S
{
    u32 ulOpenNum;
    u32 ulOpenSlice;
    u32 ulOpenOkNum;
    u32 ulOpenOkSlice;
    u32 ulOpenOkEndNum;
    u32 ulOpenOkEndSlice;

    u32 ulOutNum;
    u32 ulOutSlice;

    u32 ulCpSuspendNum;
    u32 ulCpSuspendSlice;
    u32 ulCpReadyNum;
    u32 ulCpReadySlice;
    u32 ulCpStateErrNum;
    u32 ulCpStateErrSlice;

    u32 ulSuspendReqNum;
    u32 ulSuspendReqSlice;

    u32 ulSendErrNum;           /* CPM_Send返回CPM_SEND_ERR */
    u32 ulSendErrLen;           /* CPM_Send返回CPM_SEND_ERR */
    u32 ulOmDiscardNum;         /* CPM_Send发送函数为空 */
    u32 ulOmDiscardLen;         /* CPM_Send发送函数为空 */
    u32 ulOmGetVirtErr;         /* CPM_Send获取虚拟地址异常 */
    u32 ulOmGetVirtSendLen;     /* CPM_Send获取虚拟地址异常 */

    u32 ulRevDataNum;           /* 接收到CP数据的次数 */
    u32 ulRevDatalen;           /* 接收到的CP的数据长度 */
    u32 ulHandleGetRdBuffErrNum;/* 获取读buff失败的次数统计 */
    u32 ulSendNum;              /* 从DIAG口送出去的数据次数 */
    u32 ulSendRealLen;          /* 从DIAG口送出去的数据数据长度统计 */
    u32 ulRlsBuffNum;           /* rls buff 次数统计 */
    u32 ulRlsBufLen;            /* rls buff长度统计 */
    u32 ulRdBuffFreeErrNum;     /* 释放rd buff失败的次数统计 */
    u32 ulRdBuffFreeErrLen;     /* 释放rd buff失败的长度统计 */
    u32 ulReadDoneErrNum;
    u32 ulReadDoneErrLen;

    u32 ulRevToolsNum;          /* 收到工具的数据次数 */
    u32 ulRevToolsLen;          /* 收到的工具的数据的长度 */
    u32 ulWriteAsyncOkNum;      /* 发送给CP成功的次数 */
    u32 ulWriteAsyncOkLen;      /* 发送给CP成功的长度 */
    u32 ulWriteAsyncErrNum;     /* 发送给CP失败的次数 */
    u32 ulWriteAsyncErrLen;     /* 发送给CP失败的长度 */
}PPM_PCDEV_AGENT_MNTN_T;


typedef struct CP_AGENT_TOOLS_DATA_MNTN
{
    u32 ulBuffNotEnoughNum;       /* buff空间不足次数统计 */
    u32 ulBuffNotEnoughLen;       /* buff空间不足长度统计 */

    u32 ulRingBufferPutErrNum;      /*putbuff出错统计*/
    u32 ulRingBufferPutErrLen;      /*putbuff出错统计*/
}CP_AGENT_TOOLS_DATA_MNTN_T;

typedef struct PPM_CP_AGENT_DUMP_S
{
    u32 slice;
    u32 packetlength;
    u32 totalpacket;
    u32 totalLength;
}PPM_CP_AGENT_DUMP_T;

typedef struct CP_AGETN_CTRL_S
{
    u32             cp_state;
    CONN_STATE_ENUM_UINT32 conn_state;/* 连接状态 */
    u32             cfg_write_len;  /* 配置数据写入数据长度 */
    osl_sem_id      cfg_sync_sem;   /* 配置数据同步写入信号量 */
    void *          p_handle[CP_AGENT_HANDLE_BUTT];

    osl_sem_id      sem_id;
    OM_RING_ID      ring_buf;
    spinlock_t      buf_lock;       /* 自旋锁，用来作OM数据接收的临界资源保护 */
    char*           send_buf;

    char*           reset_buff;

    PPM_PCDEV_AGENT_MNTN_T stCPAgentDebug[CP_AGENT_HANDLE_BUTT];
    CP_AGENT_TOOLS_DATA_MNTN_T stCpAgentToolsDbg;

    PPM_CP_AGENT_DUMP_T*   dump_area;
}CP_AGENT_CTRL;

/*****************************************************************************
  4 函数声明
*****************************************************************************/
void PPM_PcdevCfgMdm2ApReadCb(void);
void PPM_PcdevIndMdm2ApReadCb(void);
u32 PPM_PcdevReadPortData(CP_AGENT_HANDLE_ENUM_UINT32 enHandle);
void PPM_PcdevRlsCfgReadBuff(ADDR_STRU* addr);
void PPM_PcdevRlsIndReadBuff(ADDR_STRU* addr);
u32 PPM_PcdevRlsReadBuff(void * pUdiHandle, ADDR_STRU* addr);
void PPM_PcdevCfgEnumDoneCb(void);
void PPM_PcdevIndEnumDoneCb(void);
void PPM_PcdevCfgAp2MdmWrtieCb(char * pVirData, char *pPhyAddr, s32 size);
u32 PPM_PcdevCfgAp2Mdm(unsigned char * pVirData, u32 size);
u32 PPM_PcdevPortInit(void);
void PPM_PcdevIndSuspend(void);
void PPM_PcdevCfgSuspend(void);
void PPM_PcdevCfgStatusCB(void* context);
void PPM_PcdevIndDisableCb(void);
int PPM_PcdevRcvTask(void *para);
u32 PPM_PcdevRevToolData(u8 *pucBuffer, u32 ulLen);
void PPM_PcdevShowCfgDbgInfo(void);
u32 PPM_PcdevSendIccMsg(u32 ulMsgId, u32 ulLen, void *context);
void PPM_PcdevConnState(void *context);
int PPM_BridgeSendResetData(void);
int PPM_BridgeModemResetCb(DRV_RESET_CB_MOMENT_E enParam, int userdata);
void PPM_CpAgentDumpRec(u32 length);

/*****************************************************************************
  5 全局变量声明
*****************************************************************************/


/*****************************************************************************
  6 OTHERS定义
*****************************************************************************/




#pragma pack(pop)

#ifdef __cplusplus
    #if __cplusplus
        }
    #endif
#endif

#endif /* end of OmCommonPpm.h*/

