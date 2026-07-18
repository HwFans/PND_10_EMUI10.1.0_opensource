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


/*****************************************************************************
  1 头文件包含
**************************************************************************** */
#include "OmCpAgentPpm.h"
#include <mdrv_pcdev.h>
#include <securec.h>
#include <eagleye.h>
#include <osl_types.h>
#include <osl_malloc.h>
#include <osl_thread.h>
#include <bsp_pcdev.h>
#include <bsp_icc.h>
#include <bsp_reset.h>
#include "diag_port_manager.h"
#include "diag_system_debug.h"
#include "OmPortSwitch.h"
#include "OmCommonPpm.h"
#include "OmCpAgentSocp.h"


/* ****************************************************************************
  2 全局变量定义
**************************************************************************** */
/* 用于B5000上PCDEV设备的UDI句柄 */
CP_AGENT_CTRL       g_stCpAgentCtrl = {};
char               *g_UsbIndBufPhyAddr = 0;
char               *g_UsbIndBufVirAddr = 0;

/*****************************************************************************
  3 外部引用声明
*****************************************************************************/
extern DIAG_CHANNLE_PORT_CFG_STRU                g_stPortCfg;

/*****************************************************************************
  4 函数实现
*****************************************************************************/

/*****************************************************************************
 函 数 名     : PPM_PcdevCfgReadDataCB
 功能描述  : 用于ACPU上面底软把PCIE CDEV承载的OM CFG端口数据通过PCIE 虚拟串口发送给Atlanta
 输入参数  : enPhyPort: 物理端口
                          UdiHandle:设备句柄
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
void PPM_PcdevCfgMdm2ApReadCb(void)
{
    PPM_PcdevReadPortData(CP_AGENT_CFG_PORT_HANDLE);
    return;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevCfgReadDataCB
 功能描述  : 用于ACPU上面底软把PCIE CDEV承载的OM CFG端口数据通过PCIE 虚拟串口发送给Atlanta
 输入参数  : enPhyPort: 物理端口
                          UdiHandle:设备句柄
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
void PPM_PcdevIndMdm2ApReadCb(void)
{
    PPM_PcdevReadPortData(CP_AGENT_IND_PORT_HANDLE);
    return;
}

/*****************************************************************************
 函 数 名     : PPM_PcdevPortData
 功能描述  : 用于B5000上面底软把数据通过PCIE CDEV发送给AP侧
 输入参数  : enPhyPort: 物理端口
                          UdiHandle:设备句柄
                          enHandle: UDI设备句柄数组偏移
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
u32 PPM_PcdevReadPortData(CP_AGENT_HANDLE_ENUM_UINT32 enHandle)
{
    CPM_LOGIC_PORT_ENUM_UINT32 ulLogicPort = 0;
    void * pUdiHandle = g_stCpAgentCtrl.p_handle[enHandle];
    PCDEV_WR_ASYNC_INFO stInfo = {NULL, NULL, 0, NULL};
    u32 ulResult = 0xFFFFFFFF;
    bool bSendSucFlag = false;
    bool bAsyncSendFlag = false;
    u32 ulRet = 0;
    s32 ret = 0;
    ADDR_STRU addr;

    if (NULL == pUdiHandle)
    {
        diag_error("Input HANDLE is err\n");
        return (u32)ERR_MSP_PARA_NULL;
    }

    g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulRevDataNum++;

    (void)memset_s(&stInfo, sizeof(stInfo), 0, sizeof(stInfo));

    /* 获取PCDEV的IO CTRL口的读缓存 */
    ret = bsp_pcdev_ioctl(pUdiHandle, PCDEV_IOCTL_GET_RD_BUFF, &stInfo);
    if (BSP_OK != ret)
    {
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulHandleGetRdBuffErrNum++;
        diag_error("Call bsp_pcdev_ioctl is Failed, ret:0x%x\n", ret);
        return (u32)BSP_ERROR;
    }

    g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulRevDatalen += stInfo.u32Size;

    if(CP_AGENT_CFG_PORT_HANDLE == enHandle)
    {
        ulLogicPort = CPM_OM_CFG_COMM;
    }
    else
    {
        g_UsbIndBufPhyAddr = stInfo.pPhyAddr;
        g_UsbIndBufVirAddr = stInfo.pVirAddr;
        ulLogicPort = CPM_OM_IND_COMM;
    }

    OM_ACPU_DEBUG_CHANNEL_TRACE(enHandle, (u8*)stInfo.pVirAddr, stInfo.u32Size, OM_ACPU_CFG_PCDEV_CB, OM_ACPU_DATA);

    ulResult = CPM_ComSend(ulLogicPort, stInfo.pVirAddr, stInfo.pPhyAddr, stInfo.u32Size);
    if(CPM_SEND_ERR == ulResult)  /*当前通道已经发送失败*/
    {
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulSendErrNum++;
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulSendErrLen += stInfo.u32Size;
    }
    else if(CPM_SEND_FUNC_NULL == ulResult)   /*当前通道逻辑发送函数为空，扔掉所有数据*/
    {
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulOmDiscardNum++;
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulOmDiscardLen += stInfo.u32Size;
    }
    else if(CPM_SEND_PARA_ERR == ulResult)   /* 发送数据获取实地址异常 */
    {
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulOmGetVirtErr++;
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulOmGetVirtSendLen += stInfo.u32Size;
    }
    else if(CPM_SEND_AYNC == ulResult) //增加cpm错误码
    {
        bSendSucFlag    = true;
        bAsyncSendFlag  = true;
        ulRet           = BSP_OK;
    }
    else if(CPM_SEND_OK == ulResult)
    {
        bSendSucFlag    = true;
    }
    else
    {
        diag_error("CPM_ComSend return Error(0x%x)\n", (s32)ulResult);
    }

    /* 出错或者从NetLink Socket发出去时释放内存，只有USB发送时需要等待readdone */
    if(bAsyncSendFlag != true)
    {
        addr.virAddr = stInfo.pVirAddr;
        addr.phyAddr = stInfo.pPhyAddr;
        addr.len = stInfo.u32Size;
        ulRet = PPM_PcdevRlsReadBuff(pUdiHandle, &addr);
        if(BSP_OK != ulRet)
        {
            g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulReadDoneErrNum++;
            g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulReadDoneErrLen += stInfo.u32Size;
            diag_error("read pcdev done return Error:0x%x\n", (s32)ulRet);
        }
    }

    if ((BSP_OK == ulRet) && (true == bSendSucFlag))
    {
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulSendNum++;
        g_stCpAgentCtrl.stCPAgentDebug[enHandle].ulSendRealLen += stInfo.u32Size;
    }

    return BSP_OK;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevRlsCfgReadBuff
 功能描述  :释放PCDEV 的读buff
 输入参数  : UdiHandle:设备句柄
                          vir_addr: 虚拟地址
                          phy_addr: 物理地址
                          size:释放的内存大小
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
void PPM_PcdevRlsCfgReadBuff(ADDR_STRU* addr)
{
    if(g_stCpAgentCtrl.reset_buff == addr->virAddr)
    {
        diag_crit("reset buff no rls\n");
        return ;
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRlsBuffNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRlsBufLen += addr->len;

    PPM_PcdevRlsReadBuff(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], addr);
}
/*****************************************************************************
 函 数 名     : PPM_PcdevRlsIndReadBuff
 功能描述  :释放PCDEV 的读buff
 输入参数  : UdiHandle:设备句柄
                          vir_addr: 虚拟地址
                          phy_addr: 物理地址
                          size:释放的内存大小
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
void PPM_PcdevRlsIndReadBuff(ADDR_STRU* addr)
{
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulRlsBuffNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulRlsBufLen += addr->len;

    if (addr->phyAddr != g_UsbIndBufPhyAddr || addr->virAddr != g_UsbIndBufVirAddr)
    {
        diag_crit("phy last send:0x%lx,return buff:0x%lx\n", (uintptr_t)g_UsbIndBufPhyAddr, (uintptr_t)addr->phyAddr);
        diag_crit("vir last send:0x%lx,return buff:0x%lx\n", (uintptr_t)g_UsbIndBufVirAddr, (uintptr_t)addr->virAddr);
        return;
    }

    PPM_PcdevRlsReadBuff(g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE], addr);
}
/*****************************************************************************
 函 数 名     : PPM_PcdevRlsReadBuff
 功能描述  :释放PCDEV的读buff
 输入参数  : UdiHandle:设备句柄
                          vir_addr: 虚拟地址
                          phy_addr: 物理地址
                          size:释放的内存大小
 输出参数  : 无
 返 回 值     : BSP_ERROR/BSP_OK
*****************************************************************************/
u32 PPM_PcdevRlsReadBuff(void *pUdiHandle, ADDR_STRU* addr)
{
    PCDEV_WR_ASYNC_INFO  rw_info = {0};
    u32 ulRet;

    if(NULL != pUdiHandle)
    {
        rw_info.pVirAddr = addr->virAddr;
        rw_info.pPhyAddr = addr->phyAddr;
        rw_info.u32Size  = addr->len;
        rw_info.pDrvPriv = NULL;

        ulRet = bsp_pcdev_ioctl(pUdiHandle, PCDEV_IOCTL_RETURN_BUFF, &rw_info);
        if(ulRet)
        {
            if(pUdiHandle == g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE])
            {
                g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRdBuffFreeErrNum++;
                g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRdBuffFreeErrLen += addr->len;
            }
            else
            {
                g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulRdBuffFreeErrNum++;
                g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulRdBuffFreeErrLen += addr->len;
            }
            /* 单独复位时由于内存不是pcdev的内存可能释放失败 */
            diag_crit("return buff reurn value:0x%x\n", ulRet);
            return ulRet;
        }
    }

    return ERR_MSP_SUCCESS;
}

void PPM_PcdevCfgStatusCB(void* context)
{
    AP_CP_STATE_MSG_STRU* pStateMsg = (AP_CP_STATE_MSG_STRU*)context;

    if (PPM_PCDEV_DEV_LINK_DOWN == pStateMsg->ulState)
    {
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpSuspendNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpSuspendSlice = bsp_get_slice_value();
        diag_crit("Receive cp cfg pcdev out callback at slice 0x%x!\n", g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpSuspendSlice);
    }
    else if(PPM_PCDEV_DEV_LINK_UP == pStateMsg->ulState)
    {
        g_stCpAgentCtrl.cp_state = PPM_PCDEV_DEV_LINK_UP;

        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpReadyNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpReadySlice = bsp_get_slice_value();
        diag_crit("Receive cp cfg pcdev ready callback at slice 0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpReadySlice);
    }
    else
    {
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpStateErrNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpStateErrSlice = bsp_get_slice_value();
        diag_error("State %d is Unknow, slice:0x%x\n", (s32)pStateMsg->ulState, g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulCpStateErrSlice);
    }

    return;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevCfgPortOpen
 功能描述  : 用于初始化PCIE CDEV承载的OM CFG端口
 输入参数  : 无
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
void PPM_PcdevCfgEnumDoneCb(void)
{
    PCDEV_READ_BUFF_INFO buf_info = {};
    PPM_PCDEV_DEV_STATE_E port_status = PPM_PCDEV_DEV_LINK_UP;
    s32 ret = 0;

    if (g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE])
    {
        diag_error("The UDI Handle is not Null\n");
        return;
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenSlice = bsp_get_slice_value();

    /* open PCDEV IND通道 */
    g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] = bsp_pcdev_open(UDI_USB_ACM_GPS);
	if (!g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE])
	{
	    diag_error("open pcdev fail\n");
		return;
	}

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenOkNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenOkSlice = bsp_get_slice_value();

    /* 分配PCDEV 使用的内存 */
    buf_info.u32BuffSize = CP_AGENT_PCDEV_CFG_BUFF_SIZE;
    ret = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_RELLOC_READ_BUFF, (void *)&buf_info);
    if(ret)
    {
        diag_error("pcdev ioctl error,ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV读数据回调函数 */
    ret = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_SET_READ_CB, PPM_PcdevCfgMdm2ApReadCb);
    if (ret)
    {
        diag_error("set read cb Failed, ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV写数据回调函数 */
    ret = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_SET_WRITE_CB, PPM_PcdevCfgAp2MdmWrtieCb);
    if (ret)
    {
        diag_error("set write cb Failed, ret:0x%x\n", ret);
        return;
    }

    ret = PPM_PcdevSendIccMsg(AP_CP_REQ_CFG_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if(ret)
    {
        diag_error("send ready to cp fail, ret:0x%x\n", ret);
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenOkEndNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOpenOkEndSlice = bsp_get_slice_value();

    diag_crit("pcdev cfg port open\n");
    return;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevCfgDisableCb
 功能描述  : PCIE虚拟串口disable回调
 输入参数  : 无
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
void PPM_PcdevCfgDisableCb(void)
{
    s32 ret = 0;

    if(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] != NULL)
    {
        ret = bsp_pcdev_close(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE]);
        if(ret)
        {
            diag_error("close cfg pcdev fail, ret:0x%x\n", ret);
        }
    }

    g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] = NULL;

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOutNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulOutSlice = bsp_get_slice_value();
    diag_crit("cfg pcdev disable\n");
}
/*****************************************************************************
 函 数 名     : PPM_PcdevIndSetBuffInit
 功能描述  : PCIE虚拟串口disable回调
 输入参数  : 无
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
u32  PPM_PcdevIndSetBuffInit(PCDEV_READ_BUFF_SET_INFO *buf_info)
{
    u32 index;
    u32 offset = 0;
    static u32 isInit = 0;
    static u64 virAddr;
    static u64 phyAddr;

    if (isInit == 0)
    {
        PPM_CpAgSocpAlloc(&virAddr, &phyAddr, &buf_info->u32BuffSize);

        if (virAddr == NULL || phyAddr == NULL ||
            buf_info->u32BuffSize < CP_AGENT_PCDEV_SOCP_BUFF_SIZE)
        {
            diag_error("get socp buffer error phy %llx,ret:0x%x\n", phyAddr, buf_info->u32BuffSize);
            return BSP_ERROR;
        }
    }

    buf_info->u32BuffSize = CP_AGENT_PCDEV_IND_BUFF_SIZE;
    for(index=0;index<MAX_DESC_NUM;index++)
    {
        if(g_UsbIndBufPhyAddr == (phyAddr + (index + offset) * buf_info->u32BuffSize))
        {
            offset = 1;
        }
        buf_info->u32BuffBase[index] = phyAddr + (index + offset) * buf_info->u32BuffSize;
        buf_info->virBuffBase[index] = virAddr + (index + offset) * buf_info->u32BuffSize;
    }

    isInit = 1;
    buf_info->u32BuffNum = MAX_DESC_NUM;
    return BSP_OK;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevIndEnumDoneCb
 功能描述  : PCIE虚拟串口可用回调函数
 输入参数  : 无
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
void PPM_PcdevIndEnumDoneCb(void)
{
    PCDEV_READ_BUFF_SET_INFO buf_info = {};
    s32 ret = 0;

    if (g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE])
    {
        diag_crit("The UDI Handle is not Null\n");
        return;
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenSlice = bsp_get_slice_value();

    /* open PCDEV IND通道 */
    g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE] = bsp_pcdev_open(UDI_USB_ACM_LTE_DIAG);
	if (!g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE])
	{
	    diag_error("open pcdev fail\n");
		return;
	}

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenOkNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenOkSlice = bsp_get_slice_value();

    /* 分配PCDEV 使用的内存 *//* 内存块的个数PCDEV已经写死为128个，模块不能指定个数，只能指定每个的大小 */
    ret = PPM_PcdevIndSetBuffInit(&buf_info);
    if(ret)
    {
        diag_error("pcdev init buff failed,ret:0x%x\n", ret);
        return;
    }

    ret = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE], PCDEV_IOCTL_SET_READ_BUFF, (void *)&buf_info);
    if(ret)
    {
        diag_error("pcdev ioctl error,ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV写数据回调函数 */
    ret = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE], PCDEV_IOCTL_SET_READ_CB, PPM_PcdevIndMdm2ApReadCb);
    if (ret)
    {
        diag_error("bsp_pcdev_ioctl Failed, ret:0x%x\n", ret);
        return;
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenOkEndNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOpenOkEndSlice = bsp_get_slice_value();

    diag_crit("pcdev ind port open\n");
    return;
}
/*****************************************************************************
 函 数 名     : PPM_PcdevIndDisableCb
 功能描述  : PCIE虚拟串口disable回调
 输入参数  : 无
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
void PPM_PcdevIndDisableCb(void)
{
    s32 ret = 0;

    if(g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE] != NULL)
    {
        ret = bsp_pcdev_close(g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE]);
        if(ret)
        {
            diag_error("close ind pcdev fail, ret:0x%x\n", ret);
        }
    }

    g_stCpAgentCtrl.p_handle[CP_AGENT_IND_PORT_HANDLE] = NULL;

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOutNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulOutSlice = bsp_get_slice_value();
    diag_crit("ind pcdev disable\n");
}
/*****************************************************************************
 函 数 名     : PPM_PcdevCfgAp2MdmWrtieCb
 功能描述  : 用于处理PCIE CDEV承载的OM CFG端口的异步发送数据的回调
 输入参数  : pucData:   需要发送的数据内容
                          ulDataLen: 数据长度
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
void PPM_PcdevCfgAp2MdmWrtieCb(char * pVirData, char *pPhyAddr, s32 size)
{
    if(size < 0)
    {
        g_stCpAgentCtrl.cfg_write_len = 0;
    }
    else
    {
        g_stCpAgentCtrl.cfg_write_len = (u32)size;
    }

    osl_sem_up(&g_stCpAgentCtrl.cfg_sync_sem);

    return;
}


u32 PPM_PcdevCfgAp2Mdm(unsigned char * pVirData, u32 size)
{
    PCDEV_WR_ASYNC_INFO w_info = {};
    s32 lRet = 0;

    if(g_stCpAgentCtrl.cp_state != PPM_PCDEV_DEV_LINK_UP)
    {
        diag_error("cp is not ready, cp_state:0x%x\n", g_stCpAgentCtrl.cp_state);
        return ERR_MSP_PCDEV_LINK_DOWN;
    }

    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRevToolsNum++;
    g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulRevToolsLen += size;

    OM_ACPU_DEBUG_CHANNEL_TRACE(0, (u8*)pVirData, size, OM_ACPU_CFG_AP2MDM, OM_ACPU_DATA);

    w_info.pVirAddr = pVirData;
    w_info.u32Size  = size;
    w_info.pPhyAddr = NULL;

    lRet = bsp_pcdev_ioctl(g_stCpAgentCtrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_WRITE_ASYNC, &w_info);
    if (MDRV_OK == lRet)     /*当前发送成功*/
    {
        /* 等待数据发送完成 */
        diag_debug("Ap2Mdm ret:0x%x\n", lRet);
        osl_sem_down(&g_stCpAgentCtrl.cfg_sync_sem);
        if(g_stCpAgentCtrl.cfg_write_len != size)
        {
            g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncErrNum++;
            g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncErrLen += size;
            diag_error("pcdev readdone size:0x%x is diff from send size:0x%x\n", g_stCpAgentCtrl.cfg_write_len, size);
            return CPM_SEND_ERR;
        }

        diag_debug("Ap2Mdm 3\n");
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncOkNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncOkLen += size;

        return CPM_SEND_OK;
    }
    else /* 数据发送失败，可能会丢失工具配置 */
    {
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncErrNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulWriteAsyncErrLen += size;
        diag_error("send data to modem fail, ret:0x%x, ulLen:0x%x\n", lRet, size);
        return CPM_SEND_ERR;
    }
}

void PPM_PcdevCfgSuspend(void)
{
    PPM_PCDEV_DEV_STATE_E port_status = PPM_PCDEV_DEV_LINK_DOWN;
    s32 ret;

    ret = PPM_PcdevSendIccMsg(AP_CP_REQ_CFG_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if(ret)
    {
        diag_error("send cfg pcdev suspend msg to modem fail,ret:0x%x\n", ret);
    }
    else
    {
        diag_crit("send cfg suspend req\n");
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulSuspendReqNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_CFG_PORT_HANDLE].ulSuspendReqSlice = bsp_get_slice_value();
    }
    return;
}
void PPM_PcdevIndSuspend(void)
{
    PPM_PCDEV_DEV_STATE_E port_status = PPM_PCDEV_DEV_LINK_DOWN;
    s32 ret;

    ret = PPM_PcdevSendIccMsg(AP_CP_REQ_IND_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if(ret)
    {
        diag_error("send ind pcdev suspend msg to modem fail,ret:0x%x\n", ret);
    }
    else
    {
        diag_crit("send ind suspend req\n");
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulSuspendReqNum++;
        g_stCpAgentCtrl.stCPAgentDebug[CP_AGENT_IND_PORT_HANDLE].ulSuspendReqSlice = bsp_get_slice_value();
    }
    return;
}

/*****************************************************************************
 函 数 名     : PPM_PcdevRcvTask
 功能描述  : Pcdev接收工具数据任务
 输入参数  :
 输出参数  : 无
 返 回 值     : 无
*****************************************************************************/
int PPM_PcdevRcvTask(void *para)
{
    s32 sRet;
    s32 lLen;
    s32 lRemainlen;
    s32 lReadLen;
    u32 ulPktNum;
    u32 i;
    unsigned long   ulLockLevel;

    for (;;)
    {
        osl_sem_down(&(g_stCpAgentCtrl.sem_id));

        COVERITY_TAINTED_SET((void *)&(g_stCpAgentCtrl.ring_buf.buf));

        lLen = diag_RingBufferNBytes(g_stCpAgentCtrl.ring_buf);
        if (lLen <= 0)
        {
            continue;
        }

        ulPktNum = (u32)((lLen + CP_AGENT_RCV_PKT_SIZE - 1) / CP_AGENT_RCV_PKT_SIZE);

        lRemainlen = lLen;

        diag_debug("ulPktNum:0x%x lRemainlen:0x%x\n", ulPktNum, lRemainlen);
        PPM_CpAgentDumpRec(lRemainlen);

        for (i = 0; i < ulPktNum; i++)
        {
            lReadLen = lRemainlen > CP_AGENT_RCV_PKT_SIZE?CP_AGENT_RCV_PKT_SIZE:lRemainlen;

            sRet = diag_RingBufferGet(g_stCpAgentCtrl.ring_buf, g_stCpAgentCtrl.send_buf, lReadLen);
            if (sRet != lReadLen)
            {
                spin_lock_irqsave(&g_stCpAgentCtrl.buf_lock, ulLockLevel);
                diag_RingBufferFlush(g_stCpAgentCtrl.ring_buf);
                spin_unlock_irqrestore(&g_stCpAgentCtrl.buf_lock, ulLockLevel);
                continue;
            }

            lRemainlen -= lReadLen;

            diag_debug("lReadLen:0x%x\n", lReadLen);
            sRet = PPM_PcdevCfgAp2Mdm(g_stCpAgentCtrl.send_buf, lReadLen);
            if(sRet)
            {
                diag_error("send data to modem fail,ret:0x%x\n", sRet);
            }
        }
    }
    return 0;
}

/*****************************************************************************
 函 数 名      : PPM_PcdevRevToolData
 功能描述  : OM配置信息接收函数
 输入参数  : pucBuffer:数据内容
                           ulLen:数据长度
 输出参数  : 无
 返 回 值      : 无
*****************************************************************************/
u32 PPM_PcdevRevToolData(u8 *pucBuffer, u32 ulLen)
{
    unsigned long ulLockLevel;
    u32 ulRstl;

    if(g_stCpAgentCtrl.cp_state != PPM_PCDEV_DEV_LINK_UP)
    {
        diag_error("cp is not ready, cp_state:0x%x\n", g_stCpAgentCtrl.cp_state);
        return ERR_MSP_PCDEV_LINK_DOWN;
    }

    spin_lock_irqsave(&g_stCpAgentCtrl.buf_lock, ulLockLevel);

    if (ulLen > (u32)diag_RingBufferFreeBytes(g_stCpAgentCtrl.ring_buf))
    {
        spin_unlock_irqrestore(&g_stCpAgentCtrl.buf_lock, ulLockLevel);
        diag_error("no space\n");
        g_stCpAgentCtrl.stCpAgentToolsDbg.ulBuffNotEnoughNum++;
        g_stCpAgentCtrl.stCpAgentToolsDbg.ulBuffNotEnoughLen += ulLen;
        return ERR_MSP_GET_WRITE_BUFF_FAIL;
    }

    ulRstl = (u32)diag_RingBufferPut(g_stCpAgentCtrl.ring_buf, (s8 *)pucBuffer, (s32)ulLen);

    spin_unlock_irqrestore(&g_stCpAgentCtrl.buf_lock, ulLockLevel);

    COVERITY_TAINTED_SET((void *)&(g_stCpAgentCtrl.ring_buf.buf));

    if (ulLen == (u32)ulRstl)
    {
        osl_sem_up(&(g_stCpAgentCtrl.sem_id));
        return ERR_MSP_SUCCESS;
    }

    g_stCpAgentCtrl.stCpAgentToolsDbg.ulRingBufferPutErrNum++;
    g_stCpAgentCtrl.stCpAgentToolsDbg.ulRingBufferPutErrLen += ulLen;

    return ulRstl;
}


static inline s32 PPM_PcdevIccCb(u32 channel_id , u32 len, void* context)
{
    AP_CP_MSG_STRU icc_data = {};
    u32 ret = 0;
    PCDEV_READ_BUFF_SET_INFO buf_info = {};

    if(channel_id != (ICC_CHN_APLUSB_IFC<<16|APLUSB_IFC_FUNC_PPM))
    {
        diag_error("channel id is err, channel_id:0x%x\n", channel_id);
        return ERR_MSP_INVALID_ID;
    }

    if(len > sizeof(icc_data))
    {
        diag_error("icc len is invalid, 0x%x\n", len);
        return ERR_MSP_INALID_LEN_ERROR;
    }

    ret = (u32)bsp_icc_read(ICC_CHN_APLUSB_IFC<<16|APLUSB_IFC_FUNC_PPM, (u8 *)&icc_data, len);
    if(ret != len)
    {
        diag_error("read icc fail, ret:0x%x\n", ret);
        return BSP_ERROR;
    }

    switch(icc_data.ulMsgId)
    {
        case CP_AP_REQ_PORT_SWITCH:
            ppm_ap_port_switch_read_cb((void *)&icc_data);
            break;
        case CP_AP_REQ_CFG_PORT_STATE:
            PPM_PcdevCfgStatusCB((void *)&icc_data);
            break;
        case CP_AP_REQ_CONN_STATE:
            PPM_PcdevConnState((void *)&icc_data);
            break;

        default:
            diag_error("msg id is error, msgid:0x%x\n", icc_data.ulMsgId);
            return ERR_MSP_INVALID_ID;
    }

    return ERR_MSP_SUCCESS;
}

void PPM_PcdevConnState(void *context)
{
    AP_CP_CONN_STATE_MSG_STRU *pstConnState = (AP_CP_CONN_STATE_MSG_STRU *)context;

    if(CONN_STATE_CONNECT == pstConnState->ulState)
    {
        g_stCpAgentCtrl.conn_state = pstConnState->ulState;
        diag_crit("rev diag connect msg\n");
    }
    else if(CONN_STATE_DISCONNECT == pstConnState->ulState)
    {
        g_stCpAgentCtrl.conn_state = pstConnState->ulState;
        diag_crit("rev diag disconnect msg\n");
    }
    else
    {
        diag_error("rev diag state error, state:0x%x\n", pstConnState->ulState);
    }
}
void PPM_PcdevEventRegister(void)
{
    s32 ret;

    ret = bsp_icc_event_register((ICC_CHN_APLUSB_IFC<<16)|APLUSB_IFC_FUNC_PPM, PPM_PcdevIccCb, (void *)NULL, (void *)NULL, (void *)NULL);
    if(ret)
    {
        diag_error("icc_event_register fail, channel id:0x%x 0x%x\n", (ICC_CHN_APLUSB_IFC<<16)|APLUSB_IFC_FUNC_PPM, ret);
        return;
    }

    diag_debug("register icc event success\n");

    return;
}


u32 PPM_PcdevSendIccMsg(u32 ulMsgId, u32 ulLen, void *context)
{
    AP_CP_MSG_STRU stMsg = {};
    u32 ret = 0;
    u32 ulSendLen = 0;

    if(ulLen > PPM_PCDEV_ICC_MSG_LEN_MAX)
    {
        diag_error("msg len error, ulLen:0x%x\n", ulLen);
        return ERR_MSP_INALID_LEN_ERROR;
    }

    stMsg.ulMsgId = ulMsgId;
    stMsg.ulLen = ulLen;
    if(memcpy_s(stMsg.pMsg, sizeof(stMsg.pMsg), context, ulLen))
    {
        diag_error("memcpy_s error\n");
        return ERR_MSP_MEMCPY_S_ERROR;
    }

    ulSendLen = sizeof(stMsg.ulMsgId) + sizeof(stMsg.ulLen) + ulLen;
    ret = (u32)bsp_icc_send(ICC_CPU_APLUSB, (ICC_CHN_APLUSB_IFC<<16)|APLUSB_IFC_FUNC_PPM, (u8 *)&stMsg, ulSendLen);
    if(ulSendLen != ret)
    {
        diag_error("send ready to ap fail, ret:0x%x\n", ret);
        return ERR_MSP_DIAG_SEND_MSG_FAIL;
    }

    return ERR_MSP_SUCCESS;
}


/*****************************************************************************
 函 数 名     : PPM_PcdevPortInit
 功能描述  : PCIE承载的虚拟端口通道的初始化:包括OM IND、OM CNF等端口
 输入参数  : 无
 输出参数  : 无
 返 回 值      : BSP_OK   - 初始化成功
                           BSP_ERROR  - 初始化失败
*****************************************************************************/
u32 PPM_PcdevPortInit(void)
{
    OSL_TASK_ID task_id;
    u32 ret = 0;
    u8  pResetData[] = {
        0x7e, 0x00, 0x12, 0x00, 0x01, 0x03, 0xf9, 0x79,
        0xf7, 0x01, 0x4a, 0x23, 0xe6, 0x29, 0x00, 0x40,
        0x01, 0x10, 0x10, 0x00, 0x00, 0x00, 0x1c, 0x00,
        0x01, 0x00, 0x00, 0x40, 0x01, 0x10, 0xfb, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x71, 0xe7,
        0x7e,
    };

    g_stCpAgentCtrl.cp_state = PPM_PCDEV_DEV_LINK_DOWN;

    /* cpagent ring buff init */
    g_stCpAgentCtrl.send_buf = (char *)osl_malloc(CP_AGENT_RCV_PKT_SIZE);
    if(g_stCpAgentCtrl.send_buf == NULL)
    {
        diag_error("malloc send buff fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    g_stCpAgentCtrl.ring_buf = diag_RingBufferCreate(CP_AGENT_RCV_BUFFER_SIZE);
    if (NULL == g_stCpAgentCtrl.ring_buf)
    {
        diag_error("creat ringBuffer fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    osl_sem_init(0, &(g_stCpAgentCtrl.sem_id));
    spin_lock_init(&g_stCpAgentCtrl.buf_lock);

    /* 注册OM配置数据接收自处理任务 */
    ret = (u32)osl_task_init("rev_task", 76, 8096, PPM_PcdevRcvTask, NULL, &task_id);
    if (ret)
    {
        diag_error("create rev task fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    pcie_icc_valid_register(PPM_PcdevEventRegister);

    /* PCIE CDEV 承载的OM主动上报端口的初始化 */
    ret = mdrv_pcdev_reg_enumdonecb(PPM_PcdevIndEnumDoneCb);
    if(ret)
    {
        diag_error("reg ind pcdev enum done cb fail,ret:0x%x\n", ret);
        return ret;
    }

    ret = mdrv_pcdev_reg_disablecb(PPM_PcdevIndDisableCb);
    if(ret)
    {
        diag_error("reg ind pcdev disable cb fail,ret:0x%x\n", ret);
        return ret;
    }

    /* PCIE CDEV 承载的OM配置端口的初始化 */
    osl_sem_init(0, &g_stCpAgentCtrl.cfg_sync_sem);
    CPM_LogicRcvReg(CPM_OM_CFG_COMM, (CPM_RCV_FUNC)PPM_PcdevRevToolData);
    ret = mdrv_pcdev_reg_enumdonecb(PPM_PcdevCfgEnumDoneCb);
    if(ret)
    {
        diag_error("reg cfg pcdev enum done cb fail,ret:0x%x\n", ret);
        return ret;
    }

    ret = mdrv_pcdev_reg_disablecb(PPM_PcdevCfgDisableCb);
    if(ret)
    {
        diag_error("reg cfg pcdev disable cb fail,ret:0x%x\n", ret);
        return ret;
    }

    g_stCpAgentCtrl.reset_buff = (char*)osl_malloc(CP_AGENT_MODEM_RESET_MSG_LEN);
    if(NULL == g_stCpAgentCtrl.reset_buff)
    {
        diag_error("malloc reset buff fail\n");
        return ERR_MSP_DIAG_ALLOC_MALLOC_FAIL;
    }

    memcpy_s(g_stCpAgentCtrl.reset_buff, CP_AGENT_MODEM_RESET_MSG_LEN, pResetData, sizeof(pResetData));

    ret = (u32)bsp_reset_cb_func_register("DIAG", PPM_BridgeModemResetCb, 0, DRV_RESET_CB_PIOR_DIAG);
    if(ret)
    {
        diag_error("register reset cb fail, ret:0x%x\n", ret);
    }

    ret = PPM_CpAgSocpInit();
    if(ret)
    {
        diag_error("cp agent socp init failed\n");
    }

    g_stCpAgentCtrl.dump_area = (PPM_CP_AGENT_DUMP_T*)bsp_dump_register_field(DUMP_MODEMAP_DIAG_PPM, "diag_ppm", 
                            0, 0, PPM_CP_AGENT_DUMP_PACKET_NUM*sizeof(PPM_CP_AGENT_DUMP_T), 0);
	
	if (g_stCpAgentCtrl.dump_area == NULL) {
		diag_error("register diag ppm field alloc failed\n");
	} 

    diag_crit("cp agent init ok\n");
    return BSP_OK;
}
int PPM_BridgeSendResetData(void)
{
    u32 ulRet = ERR_MSP_SUCCESS;
    u8* phyAddr = NULL;

    /* if diag is connect report reset msg, other no report */
    if((CONN_STATE_CONNECT == g_stCpAgentCtrl.conn_state)&&(g_stCpAgentCtrl.reset_buff != NULL))
    {
        phyAddr = (u8*)virt_to_phys(g_stCpAgentCtrl.reset_buff);

        ulRet = CPM_ComSend(CPM_OM_CFG_COMM, g_stCpAgentCtrl.reset_buff, phyAddr, CP_AGENT_MODEM_RESET_MSG_LEN);
        if((ulRet != CPM_SEND_AYNC)&&(ulRet != CPM_SEND_OK))
        {
            diag_error("send modem reset msg fail, ret:0x%x\n", ulRet);
        }
        else
        {
            diag_crit("send modem reset msg success\n");
        }
    }

    return ERR_MSP_SUCCESS;
}

int PPM_BridgeModemResetCb(DRV_RESET_CB_MOMENT_E enParam, int userdata)
{
    int ret = ERR_MSP_INVALID_ID;

    if(enParam == MDRV_RESET_CB_BEFORE)
    {
        ret = PPM_BridgeSendResetData();
        g_stCpAgentCtrl.conn_state = CONN_STATE_DISCONNECT;
    }
    else if(enParam == MDRV_RESET_CB_AFTER)
    {
        ret = PPM_PcdevSendIccMsg(AP_CP_REQ_PORT_SYNC, sizeof(g_stPortCfg.enPortNum), (void *)&g_stPortCfg.enPortNum);
        if(ret)
        {
            diag_error("send port sync req fail,ret:0x%x\n", ret);
        }
    }

    return ret;
}

void PPM_PcdevShowDbgInfo(CP_AGENT_HANDLE_ENUM_UINT32 type)
{
    diag_crit("cp state:0x%x\n", g_stCpAgentCtrl.cp_state);

    if((type != CP_AGENT_IND_PORT_HANDLE)&&(type != CP_AGENT_CFG_PORT_HANDLE))
    {
        diag_error("type error, ind type 0, cfg type 1\n");
    }

    diag_crit("open pcdev handle num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenNum);
    diag_crit("open pcdev handle slice:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenSlice);
    diag_crit("open pcdev handle ok num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenOkNum);
    diag_crit("open pcdev handle ok slice:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenOkSlice);
    diag_crit("open pcdev handle ok end num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenOkEndNum);
    diag_crit("open pcdev handle ok end slice:0x%x\n\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOpenOkEndSlice);

    diag_crit("pcdev disable num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOutNum);
    diag_crit("pcdev disable slice:0x%x\n\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOutSlice);

    diag_crit("cp suspend num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpSuspendNum);
    diag_crit("cp suspend slice:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpSuspendSlice);
    diag_crit("cp ready num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpReadyNum);
    diag_crit("cp ready slice:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpReadySlice);
    diag_crit("cp state err num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpStateErrNum);
    diag_crit("cp state err slice:0x%x\n\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulCpStateErrSlice);

    diag_crit("send suspend req num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSuspendReqNum);
    diag_crit("send suspend req slice:0x%x\n\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSuspendReqSlice);

    diag_crit("cpm send err num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSendErrNum);
    diag_crit("cpm send err len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSendErrLen);
    diag_crit("cpm send func is null num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOmDiscardNum);
    diag_crit("cpm send func is null len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOmDiscardLen);
    diag_crit("cpm send parm err num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOmGetVirtErr);
    diag_crit("cpm send parm err len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulOmGetVirtSendLen);

    diag_crit("rev cp data num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRevDataNum);
    diag_crit("rev cp data len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRevDatalen);
    diag_crit("get rd buff fail num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulHandleGetRdBuffErrNum);
    diag_crit("send data sum num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSendNum);
    diag_crit("send data sum len:0x%x\n\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulSendRealLen);
    diag_crit("rls buff num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRlsBuffNum);
    diag_crit("rls buff len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRlsBufLen);
    diag_crit("rls buff err num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRdBuffFreeErrNum);
    diag_crit("rls buff err len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRdBuffFreeErrLen);
    diag_crit("read done err num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulReadDoneErrNum);
    diag_crit("read done err len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulReadDoneErrLen);

    diag_crit("rev tools data num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRevToolsNum);
    diag_crit("rev tools data len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulRevToolsLen);
    diag_crit("write async to cp Ok num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulWriteAsyncOkNum);
    diag_crit("write async to cp Ok len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulWriteAsyncOkLen);
    diag_crit("write async to cp ok num:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulWriteAsyncErrNum);
    diag_crit("write async to cp ok len:0x%x\n", g_stCpAgentCtrl.stCPAgentDebug[type].ulWriteAsyncErrLen);

    return;
}

void PPM_PcdevShowCfgDbgInfo(void)
{
    diag_crit("ring buff not enough num:0x%x\n", g_stCpAgentCtrl.stCpAgentToolsDbg.ulBuffNotEnoughNum);
    diag_crit("ring buff not enough len:0x%x\n", g_stCpAgentCtrl.stCpAgentToolsDbg.ulBuffNotEnoughLen);
    diag_crit("put buff err num:0x%x\n", g_stCpAgentCtrl.stCpAgentToolsDbg.ulRingBufferPutErrNum);
    diag_crit("put buff err len:0x%x\n", g_stCpAgentCtrl.stCpAgentToolsDbg.ulRingBufferPutErrLen);

    return;
}

/*****************************************************************************
 函 数 名  : PPM_CpAgentDumpRec
 功能描述  : 记录从pcdev收到的信息到dump中
 输入参数  :  记录长度

 输出参数  : 无

*****************************************************************************/
void PPM_CpAgentDumpRec(u32 length)
{
    static u32 TotalLength = 0;
    static u32 TotalPacket = 0;
    PPM_CP_AGENT_DUMP_T* dump_area = NULL;

    if(g_stCpAgentCtrl.dump_area != NULL){
        dump_area = g_stCpAgentCtrl.dump_area+TotalPacket%PPM_CP_AGENT_DUMP_PACKET_NUM;
        TotalLength += length;
        TotalPacket ++;
        dump_area->slice = bsp_get_slice_value();
        dump_area->totalLength = TotalLength;
        dump_area->packetlength = length;
        dump_area->totalpacket = TotalPacket;
    }
}
