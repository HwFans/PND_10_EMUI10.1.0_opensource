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
#ifndef __MDRV_ADC_H__
#define __MDRV_ADC_H__

#ifdef __cplusplus
extern "C"
{
#endif


/*****************************************************************************
     *                           Attention                           *
******************************************************************************
* Description : Driver for adc
* Core        : Acore、Ccore、ll1c、mcore
* Header File : the following head files need to be modified at the same time
*             : /acore/mdrv_adc.h 
*             : /ccore/mdrv_adc.h 
              : /ll1c/mdrv_adc.h 
              : /mcore/mdrv_adc.h 
              : /dsp/mdrv_adc.h 
******************************************************************************/
/*共享区域数据边界魔幻数*/
#define ADC_MAGIC_DATA (0x5A5A5A5A)

/* 支持的物理通道号列表 */
typedef enum ADC_CHANNEL_ID{
    ADC_CHANNEL_MIN = 0,                    /*0*/
    /**********HKADC**********/
    HKADC_CHANNEL_MIN = ADC_CHANNEL_MIN,    /*0*/
    HKADC_CHANNEL_0 = HKADC_CHANNEL_MIN,    /*0*/
    HKADC_CHANNEL_1,                        /*1*/
    HKADC_CHANNEL_2,                        /*2*/
    HKADC_CHANNEL_3,                        /*3*/
    HKADC_CHANNEL_4,                        /*4*/
    HKADC_CHANNEL_5,                        /*5*/
    HKADC_CHANNEL_6,                        /*6*/
    HKADC_CHANNEL_7,                        /*7*/
    HKADC_CHANNEL_8,                        /*8*/
    HKADC_CHANNEL_9,                        /*9*/
    HKADC_CHANNEL_10,                       /*10*/
    HKADC_CHANNEL_11,                       /*11*/
    HKADC_CHANNEL_12,                       /*12*/
    HKADC_CHANNEL_13,                       /*13*/
    HKADC_CHANNEL_14,                       /*14*/
    HKADC_CHANNEL_MAX,                      /*15*/
    /********HKADC END********/
    /**********XOADC**********/
    XOADC_CHANNEL_MIN = HKADC_CHANNEL_MAX,  /*15*/
    XOADC_CHANNEL_0 = XOADC_CHANNEL_MIN,    /*15*/
    XOADC_CHANNEL_MAX,                      /*16*/
    /********XOADC END********/
    ADC_CHANNEL_MAX = XOADC_CHANNEL_MAX,    /*16*/
    ADC_CHANNEL_NUM = ADC_CHANNEL_MAX,      /*16*/
} ADC_CHANNEL_ID;

typedef struct adc_data
{
    unsigned short code;       /*adc转换的码值*/
    unsigned short code_r;     /*adc转换的码值按位取反*/
    unsigned short voltage;    /*adc转换的电压值*/
    unsigned short voltage_r;  /*adc转换的电压值按位取反*/
} adc_data;

/* 共享区域数据排布结构体 */
typedef struct adc_data_shm
{
    unsigned int magic_start;   /*其值为ADC_MAGIC_DATA*/
    struct adc_data data[ADC_CHANNEL_NUM];
    unsigned int magic_end;     /*其值为ADC_MAGIC_DATA*/
} adc_data_shm;

/* 支持的逻辑通道号列表 */
typedef enum ADC_LOGIC_CHANNEL
{
    ADC_LOGIC_CHANNEL_MIN = 0,
    ADC_LOGIC_CHANNEL_BATTERY = 0,
    ADC_LOGIC_CHANNEL_PA0 = 1,
    ADC_LOGIC_CHANNEL_PA1 = 2,
    ADC_LOGIC_CHANNEL_XO  = 3,
    ADC_LOGIC_CHANNEL_PA2 = 4,
    ADC_LOGIC_CHANNEL_PA3 = 5,
    ADC_LOGIC_CHANNEL_SIM_CARD = 8,
    ADC_LOGIC_CHANNEL_BAT_ET = 16,
    ADC_LOGIC_CHANNEL_MAX
} ADC_LOGIC_CHANNEL;

typedef enum ADC_GET_MODE
{
    ADC_GET_ICC = 0,            /*icc通信方式，实时获取*/
    ADC_GET_SHM,                /*共享区域方式，延时获取*/
} ADC_GET_MODE;

typedef struct adc_cvt
{
    unsigned short code;        /*adc转换的码值*/
    unsigned short voltage;     /*adc转换的电压值*/
    int            temperature; /*adc转换的温度值*/
} adc_cvt;

enum MODULE_ID {
    TSENSOR_ID = 0x0,
    HKADC_ID,
    MODULE_ID_MAX,
};

struct param {
    unsigned int channel;
    unsigned int mode;
};

int mdrv_get_temperature_info(enum MODULE_ID module_id, int channel_id, struct adc_cvt *cvt);

/*******************************************************************************
* 函 数 名  : mdrv_adc_logic2phy
* 功能描述  : 将逻辑通道号转换为物理通道号。
* 输入参数  : logic_channel_id--逻辑通道号，其取值范围参见枚举变量ADC_LOGIC_CHANNEL，
*             取值区间[ADC_LOGIC_CHANNEL_XO, ADC_LOGIC_CHANNEL_MAX)，终端可根据具体
*             需求自行增加所支持的逻辑通道号。
* 输出参数  : 无
* 返 回 值  : < 0 时，表示函数执行失败。
*             >=0 时，表示函数执行成功，其值表示逻辑通道号所对应的物理通道号。
* 其它说明  : 当调用该函数失败时请打印该函数返回值，便于问题定位。
*******************************************************************************/
int mdrv_adc_logic2phy(ADC_LOGIC_CHANNEL logic_channel_id);

/*******************************************************************************
* 函 数 名  : mdrv_adc_get
* 功能描述  : 获取物理通道号为phy_channel_id的ADC转换码值、电压值、温度值。
* 输入参数  : phy_channel_id--物理通道号。
*             mode          --指定获取ADC转换码值、电压值、温度值的方式，其取值参见
*             枚举变量ADC_GET_MODE。
* 输出参数  : cvt           --用于向调用者返回ADC转换码值、电压值、温度值。
* 返 回 值  : 0 时，表示函数执行成功。
*             其他，表示函数执行失败。
* 其它说明  : 当调用该函数失败时请打印该函数返回值，便于问题定位。
*******************************************************************************/
int mdrv_adc_get(int phy_channel_id, ADC_GET_MODE mode, struct adc_cvt* cvt);

/*****************************************************************************
     *                        Attention   END                        *
*****************************************************************************/
int mdrv_adc_init(unsigned long adc_base,unsigned int adc_len);

#ifdef __cplusplus
}
#endif

#endif

