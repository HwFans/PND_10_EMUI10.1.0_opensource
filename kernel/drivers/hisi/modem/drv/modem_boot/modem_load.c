 /*
 * Copyright (C) Huawei Technologies Co., Ltd. 2017-2018. All rights reserved.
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

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/io.h>
#include <linux/gpio.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/clk.h>
#include <linux/msi.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/irqdesc.h>
#include <linux/irqdomain.h>
#include <linux/irqchip/chained_irq.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/kthread.h>
#include <linux/printk.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/regulator/consumer.h>
#include <linux/dma-mapping.h>
#include <linux/syscalls.h>
#include <linux/version.h>
#include <securec.h>
#include "adrv.h"
#include <bsp_pcie.h>
#include <bsp_dump.h>
#include <bsp_print.h>
#include "modem_boot.h"
#include "modem_load.h"
#include "ddr_test_dev.h"

struct modem_load_info g_modem_load_info;
struct pcie_msi_cmd_send_data *g_cmd_send_data = NULL;
struct pcie_msi_cmd_resp_data *g_cmd_resp_data = NULL;
void *g_boot_load_memory = NULL;
void *g_boot_xloader_dbg_memory = NULL;


struct modem_load_debug_info  g_modem_load_dbg_info[MODEM_LOAD_IMG_MAX] = {0};
struct modem_load_debug_info  g_modem_load_xloader_dbg_info = {0};

void *g_dma_img_virt_addr = NULL;
unsigned long g_dma_img_phy_addr = 0;


struct modem_load_img_info  g_boot_image_info[MODEM_LOAD_IMG_MAX] =
{
    {MODEM_LOAD_IMG_NVDEFAULT,     MODEM_LOAD_FILE_NON_FS,  NVM_IMAGE_PATH,      PARTITION_MODEM_NVDEFAULT_NAME},
    {MODEM_LOAD_IMG_NVBACK,        MODEM_LOAD_FILE_NON_FS,  NVM_IMAGE_PATH,      PARTITION_MODEM_NVBACKUP_NAME},
    {MODEM_LOAD_IMG_NVIMG,         MODEM_LOAD_FILE_FS,      NVM_IMAGE_PATH,      PARTITION_MODEM_NVIMG_NAME},
    {MODEM_LOAD_IMG_NVDLOAD,       MODEM_LOAD_FILE_NON_FS,  NVM_IMAGE_PATH,      PARTITION_MODEM_NVDLOAD_NAME},
    {MODEM_LOAD_IMG_NVCUST,        MODEM_LOAD_FILE_NON_FS,  NVM_IMAGE_PATH,      PARTITION_MODEM_NVDLOAD_CUST_NAME},
    {MODEM_LOAD_IMG_UCE,           MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "uce.bin"},
    {MODEM_LOAD_IMG_FASTBOOT,      MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "fastboot.img"},
    {MODEM_LOAD_IMG_FASTBOOT_TEST, MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "fastboot_ddrtest.img"},
    {MODEM_LOAD_IMG_DTS,           MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "modem_dt.img"},
    {MODEM_LOAD_IMG_LPM3,          MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "lpmcu.bin"},
    {MODEM_LOAD_IMG_HIFI,          MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "hifi.bin"},
    {MODEM_LOAD_IMG_TEEOS,         MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "trustedcore.img"},
    {MODEM_LOAD_IMG_BL31,          MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "bl31.bin"},
    {MODEM_LOAD_IMG_BOOTIMG,       MODEM_LOAD_FILE_FS,      MODEM_FW_IMAGE_PATH, "boot.img"},
};

static int modem_load_get_file_name(char *file_name, const struct modem_load_img_info *image)
{
    /* 尝试以sec_开头的安全镜像 */
    file_name[0] = '\0';
    strncat_s(file_name, FILE_NAME_MAX_LEN, image->dir, strlen(image->dir));
    strncat_s(file_name, FILE_NAME_MAX_LEN, image->name, strlen(image->name));

    return 0;
}

int modem_load_get_base_addr(void)
{
    unsigned long ep_boot_load_addr   = 0;
    unsigned long ep_boot_load_size   = 0;

    /*get ep boot load addr*/
    ep_boot_load_addr = bsp_pcie_boot_get_bar_addr(PCIE_BAR_BOOT_LOAD);
    ep_boot_load_size = bsp_pcie_boot_get_bar_size(PCIE_BAR_BOOT_LOAD);
    if (!ep_boot_load_addr || !ep_boot_load_size) {
        printk(KERN_ERR "[MODEM_LOAD]ep_boot_load_resource_start fail, ep_boot_load_addr 0x%lx, ep_boot_load_size 0x%lx\n",
                ep_boot_load_addr, ep_boot_load_size);
        return -1;
    }

    g_modem_load_info.pcie_load_img_virt_addr = (void *)ioremap(ep_boot_load_addr, ep_boot_load_size);
    if (g_modem_load_info.pcie_load_img_virt_addr == NULL) {
        printk(KERN_ERR "[MODEM_LOAD]pcie_load_img_virt_addr ioremap fail!\n");
        return -1;
    }

    return 0;
}

void modem_load_put_base_addr(void)
{
    if (g_modem_load_info.pcie_load_img_virt_addr != NULL) {
        iounmap(g_modem_load_info.pcie_load_img_virt_addr);
        g_modem_load_info.pcie_load_img_virt_addr = NULL;
    }
}

int modem_load_get_file_size(const char *filename)
{
    int ret = 0;
    struct kstat kstattmp = {0};
    mm_segment_t old_fs;

    old_fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    ret = vfs_stat(filename, &kstattmp);
    if (ret) {
        printk(KERN_ERR"[MODEM_LOAD]get file %s size failed, ret = 0x%x ", filename, ret);
        goto err;
    }

    set_fs(old_fs);
    return kstattmp.size;

err:
    set_fs(old_fs);
    return ret;
}

/* ADD for DDR test project: only need to load 2 image and the image name change
   xloader.bin -> xloader_test.bin
   fastboot.bin -> fastboot_test.bin */
int modem_load_mode_get(void)
{
    int ret = 0;

    ret = ddr_test_get_boot_flag();
    printk(KERN_ERR"[MODEM_LOAD]DDR Test Flag = %d", ret);

    return ret;
}

int modem_load_get_xloader_path(char *xloader_path)
{
    int ddr_test_mode = 0;
    ddr_test_mode = modem_load_mode_get();

    xloader_path[0] = '\0';
    if (ddr_test_mode) {
        strncat_s(xloader_path, FILE_NAME_MAX_LEN, MODEM_FW_XLOADER_DDRTEST, strlen(MODEM_FW_XLOADER_DDRTEST));
    } else {
        strncat_s(xloader_path, FILE_NAME_MAX_LEN, MODEM_FW_XLOADER_PATH, strlen(MODEM_FW_XLOADER_PATH));
    }

    return 0;
}

int modem_load_send_xloader(void)
{
    int ret = 0;
    int ret_len = 0;
    int xloader_size = 0;
    u32 file_length = 0;
    u32 read_feedback = 0;
    struct file *file_handle = NULL;
    char file_name[FILE_NAME_MAX_LEN] = {0};
    char *file_name_ptr = &file_name[0];
    void *bar_addr = g_modem_load_info.pcie_load_img_virt_addr;
    void *mem_addr = g_boot_load_memory;
    loff_t offset_adp = 0;

    ret = modem_load_get_xloader_path(file_name_ptr);
    file_handle = filp_open(file_name, O_RDONLY, 0);
    if ((!file_handle) || (IS_ERR(file_handle))) {
        printk(KERN_ERR"[MODEM_LOAD]fail to open file '/data/xloader.bin'\n");
        ret = (int)PTR_ERR(file_handle);
        return -1;
    }
    g_modem_load_xloader_dbg_info.load_flag = 1;

    xloader_size = modem_load_get_file_size(file_name);
    if(xloader_size > MODEM_BOOT_LOAD_SIZE) {
        printk(KERN_ERR "[MODEM_LOAD]xloader size too large, size = %d\n", xloader_size);
        ret = -1;
        goto err_read_file;
    }
    g_modem_load_xloader_dbg_info.receive_len = xloader_size;

    do {
       offset_adp = (loff_t)file_length;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,14,0)
       ret_len = kernel_read(file_handle, (char*)mem_addr, 1024, &offset_adp);
#else
       ret_len = kernel_read(file_handle, offset_adp, (char*)mem_addr, 1024);
#endif

        if (ret_len < 0) {
            printk(KERN_ERR"[MODEM_LOAD]fail to read xloader\n");
            goto err_read_file;
        }
        memcpy_toio(bar_addr, mem_addr, ret_len);
        bar_addr += ret_len;
        mem_addr += ret_len;
        file_length += ret_len;
    } while ((ret_len > 0) && (file_length < xloader_size));

    read_feedback = readl(g_modem_load_info.pcie_load_img_virt_addr + file_length - 4);
    g_modem_load_xloader_dbg_info.send_len = file_length;
    g_modem_load_xloader_dbg_info.finish_status = PCIE_CMD_RESP_BOOT;

err_read_file:
    filp_close(file_handle, NULL);

    return ret;
}

irqreturn_t modem_load_msi_int_isr(int irq, void* dev_info)
{
    struct pcie_trans_msg_info resp_msg = {
        .msi_id = 0,
        .cmd_len = 0,
        .cmd_data_addr = (void *)g_cmd_resp_data,
    };

    if(bsp_pcie_rc_read_msg(&resp_msg)) {
        printk(KERN_ERR"[MODEM_LOAD]read pcie msg error, check msg len and cmd data addr!\n");
        return IRQ_HANDLED;
    }

    bsp_pcie_rc_read_clear();
    up(&g_modem_load_info.msi_cmd_semaphore);
    return IRQ_HANDLED;
}

void modem_load_dma_flush(void *addr, unsigned long size)
{
    unsigned long long g_pcie_dev_mask = 0xffffffffffULL;
    g_modem_load_info.dev.dma_mask = (unsigned long long *)(&g_pcie_dev_mask);
    (void)dma_map_single(&g_modem_load_info.dev, addr, size, DMA_TO_DEVICE);
}

int modem_load_read_fs(struct pcie_msi_cmd_resp_data* pdata, int* ret_len)
{
    int ret = 0;
    char file_name[FILE_NAME_MAX_LEN] = {0};
    char *file_name_ptr = &file_name[0];
    struct file *file_handle = NULL;
    struct modem_load_img_info* st_img;
    loff_t offset_adp = 0;


    st_img = &g_boot_image_info[pdata->cmd_type];
    ret = modem_load_get_file_name(file_name_ptr, st_img);
    if (ret) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to get file name, ret = %d\n", ret);
        return ret;
    }

    printk(KERN_ERR"[MODEM_LOAD]:loading %s\n", st_img->name);

    file_handle = filp_open(file_name, O_RDONLY, 0);
    if (IS_ERR_OR_NULL(file_handle)) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to open '%s', ret = %ld\n", file_name, PTR_ERR(file_handle));
        ret = (int)PTR_ERR(file_handle);
        return ret;
    }
     offset_adp = pdata->offset;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,14,0)
    *ret_len = kernel_read(file_handle, (char*)g_modem_load_info.pcie_dma_virt_addr, pdata->des_len, &offset_adp);
#else
    *ret_len = kernel_read(file_handle, offset_adp, (char*)g_modem_load_info.pcie_dma_virt_addr, pdata->des_len);
#endif
    if ((*ret_len < 0) || (*ret_len > PCIE_IMAGE_DMA_SIZE)) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to read '%s', ret_len = 0x%x\n", file_name, *ret_len);
        ret = -1;
        goto error_read_file;
    }

error_read_file:
    filp_close(file_handle, NULL);
    return ret;
}

int modem_load_read_non_fs(struct pcie_msi_cmd_resp_data* pdata, int* ret_len)
{
    int ret = 0;
    int ret_close;
    unsigned int fd = 0;
    loff_t size = 0;
    mm_segment_t fs;
    char blk_path[128] = "";
    char *blk_path_ptr = &blk_path[0];

    ret = flash_find_ptn(g_boot_image_info[pdata->cmd_type].name, blk_path_ptr);
    if (ret < 0) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to get '%s', ret = %d\n", g_boot_image_info[pdata->cmd_type].name, ret);
        return -1;
    }

    fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    ret = sys_open(blk_path, O_RDONLY, 0600);
    if (ret < 0) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to open file '%s', ret = %d\n", blk_path, ret);
        goto error_open_file;
    }

    fd = (unsigned long)ret;

    ret = sys_ioctl(fd, BLKGETSIZE64, (unsigned long)&size);
    if (ret < 0) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to get file '%s' size, ret = %d\n", blk_path, ret);
        goto error_ioctl_file;
    }

    if (pdata->offset > size || (pdata->offset + (loff_t)pdata->des_len > size)) {
        ret = -1;
        printk(KERN_ERR"[MODEM_LOAD]: error args for <%s>, offset = %u, data_len = %u, size = %lld\n",
               blk_path, pdata->offset, pdata->des_len, size);
        goto error_ioctl_file;
    }

    ret = sys_lseek(fd, pdata->offset, SEEK_SET);
    if (ret < 0) {
        printk(KERN_ERR"[MODEM_LOAD]:fail to seek file '%s', offset = %u, ret = %d\n", blk_path, pdata->offset, ret);
        goto error_ioctl_file;
    }

    *ret_len = sys_read(fd, g_modem_load_info.pcie_dma_virt_addr, pdata->des_len);
    if (*ret_len != pdata->des_len) {
        ret = -1;
        printk(KERN_ERR"[MODEM_LOAD]:<%s> read fail, des_len %zu, ret_len %ld!\n", blk_path, pdata->des_len, *ret_len);
        goto error_ioctl_file;
    }
    ret = 0;

error_ioctl_file:
    ret_close = sys_close(fd);
    if(ret_close) {
        ret = -1;
        printk(KERN_ERR"[MODEM_LOAD]:<%s> close failed, ret %ld!\n", blk_path, ret_close);
    }

error_open_file:
    set_fs(fs);

    return ret;
}

int modem_load_read_file(struct pcie_msi_cmd_resp_data* pdata, int* ret_len)
{
    int ret = 0;

    if(g_boot_image_info[pdata->cmd_type].file_type == MODEM_LOAD_FILE_FS)
    {
        ret = modem_load_read_fs(pdata, ret_len);
        if(ret)
        {
            printk(KERN_ERR"[MODEM_LOAD]: read fs file fail, ret %d.\n", ret);
            return ret;
        }
    }
    else if(g_boot_image_info[pdata->cmd_type].file_type == MODEM_LOAD_FILE_NON_FS)
    {
        ret = modem_load_read_non_fs(pdata, ret_len);
        if(ret)
        {
            printk(KERN_ERR"[MODEM_LOAD]: read fs file fail, ret %d.\n", ret);
            return ret;
        }
    }
    else
    {
        printk(KERN_ERR"[MODEM_LOAD]: read file type[%d] error.\n", g_boot_image_info[pdata->cmd_type].file_type);
        return -1;
    }

    return ret;
}

int modem_load_img_type_check(enum modem_load_img_type img_type)
{
    int ret = 0;

    if (img_type >= MODEM_LOAD_IMG_MAX) {
        printk(KERN_ERR"[MODEM_LOAD]: msg image type read error, imagetype %d. \n", img_type);
        return ret;
    }

    if (img_type == MODEM_LOAD_IMG_FASTBOOT) {
        modem_load_save_xloader();
    }

    if (img_type == MODEM_LOAD_FINISH) {
        g_modem_load_dbg_info[img_type].load_flag = 1;
        return MODEM_BOOT_LOAD_FINISH;
    } else {
        return 0;
    }
}

void bsp_modem_load_shutdown_handle(void)
{
    printk(KERN_ERR"[MODEM_LOAD]: modem load shutdown start \n");

    bsp_modem_load_thread_hold_enable();

    msleep(100); //wait for last ep dma read complete
    printk(KERN_ERR"[MODEM_LOAD]: modem load shutdown complete \n");
}

static int modem_load_get_thread_flag(int nr)
{
    return g_modem_load_info.thread_flags & BIT(nr);
}

static int modem_load_thread(void *data)
{
    int ret = 0;
    int transfer_size = 0;
    struct pcie_msi_cmd_resp_data pdata;
    struct pcie_trans_msg_info send_msg = {0};

    do {
        if (down_interruptible(&g_modem_load_info.msi_cmd_semaphore) != 0) {
            printk(KERN_ERR"[MODEM_LOAD]: down_interruptible return error\n");
            continue;
        }

        if (modem_load_get_thread_flag(MODEM_LOAD_THREAD_FLAG_BIT_SIGNAL_HALT)) {
            set_bit(MODEM_LOAD_THREAD_FLAG_BIT_STATE_HALT, &g_modem_load_info.thread_flags);
            printk(KERN_ERR "[MODEM_LOAD]modem load thread receive halt signal\n");
            continue;
        }

        /* read msi bar msg from global variable, then clear */
        pdata.cmd_type = g_cmd_resp_data->cmd_type;
        pdata.offset = g_cmd_resp_data->offset;
        pdata.des_len = g_cmd_resp_data->des_len;
        if (pdata.des_len > PCIE_IMAGE_DMA_SIZE) {
            printk(KERN_ERR"[MODEM_LOAD]: msg transfer_size error %d \n", pdata.des_len);
            continue;
        }
        ret = modem_load_img_type_check(pdata.cmd_type);
        if (!ret) {
            ret = memset_s(g_cmd_resp_data, sizeof(*g_cmd_resp_data), 0, sizeof(struct pcie_msi_cmd_resp_data));
            if (ret) {
                printk(KERN_ERR"[MODEM_LOAD]: fail to clear memory, ret = %d\n", ret);
                continue;
            }
            /* read image file to malloc buffer */
            ret = modem_load_read_file(&pdata, &transfer_size);
            if (ret) {
                printk(KERN_ERR"[MODEM_LOAD]: fail to read file, ret = %d\n", ret);
                continue;
            }

            /* read finish, send msi bar msg to modem */
            g_cmd_send_data->cmd_type = pdata.cmd_type;
            g_cmd_send_data->ap_len = transfer_size;
            g_cmd_send_data->cmd_status = PCIE_CMD_RESP_BOOT;
            send_msg.msi_id = PCIE_MSI_ID_SYSBOOT;
            send_msg.cmd_len = sizeof(struct pcie_msi_cmd_send_data);
            send_msg.cmd_data_addr = (void *)g_cmd_send_data;
            ret = bsp_pcie_rc_send_msg(&send_msg);
            if (ret) {
                printk(KERN_ERR"[MODEM_LOAD]: img <%s> msg write fail, ret = %d\n",
                       g_boot_image_info[pdata.cmd_type].name, ret);
                continue;
            }
        }
        else if (ret == MODEM_BOOT_LOAD_FINISH) {
            bsp_modem_boot_trigger_event(MODEM_BOOT_STATE_LOAD_DONE);
            continue;
        } else {
            continue;
        }

        /* modem load debug info */
        g_modem_load_dbg_info[pdata.cmd_type].load_flag ++;
        g_modem_load_dbg_info[pdata.cmd_type].receive_offset = pdata.offset;
        g_modem_load_dbg_info[pdata.cmd_type].receive_len = pdata.des_len;
        g_modem_load_dbg_info[pdata.cmd_type].send_len = transfer_size;
        g_modem_load_dbg_info[pdata.cmd_type].finish_status = PCIE_CMD_RESP_BOOT;
    } while(1);

    return ret;
}

void modem_load_debug_print(void)
{
    u32 i = 0;

    printk(KERN_ERR"*************************** MODEM BOOT LOAD DEBUG INFO BEGIN ************************** \n");
    printk(KERN_ERR"                          load_flag; receive_offset; receive_len; send_len; finish_flag \n");
    printk(KERN_ERR"<xx> A->B xloader.bin     : %08d; 0x%08x; 0x%08x; 0x%08x; %08d; \r\n",
           g_modem_load_xloader_dbg_info.load_flag,
           g_modem_load_xloader_dbg_info.receive_offset,
           g_modem_load_xloader_dbg_info.receive_len,
           g_modem_load_xloader_dbg_info.send_len,
           g_modem_load_xloader_dbg_info.finish_status);

    for (i = 0; i < MODEM_LOAD_IMG_MAX; i++)
    {
        printk(KERN_ERR"<%02d> %-20s : %08d; 0x%08x; 0x%08x; 0x%08x; %08d; \r\n", i, g_boot_image_info[i].name,
               g_modem_load_dbg_info[i].load_flag,
               g_modem_load_dbg_info[i].receive_offset,
               g_modem_load_dbg_info[i].receive_len,
               g_modem_load_dbg_info[i].send_len,
               g_modem_load_dbg_info[i].finish_status);
    }
    printk(KERN_ERR"**************************** MODEM BOOT LOAD DEBUG INFO END *************************** \n");
}

int modem_xloader_dbg_mem_init(void)
{
    int ret = 0;

#ifdef CONFIG_XLOADER_DBG
    if (g_boot_xloader_dbg_memory == NULL) {
        g_boot_xloader_dbg_memory = (void *)kzalloc(MODEM_BOOT_LOAD_SIZE, GFP_KERNEL);
        if (g_boot_xloader_dbg_memory == NULL) {
            printk(KERN_ERR "[MODEM_LOAD]fail to alloc xloader debug memory\n");
        }
    } else {
        ret = memset_s(g_boot_xloader_dbg_memory, MODEM_BOOT_LOAD_SIZE, 0, MODEM_BOOT_LOAD_SIZE);
        if (ret) {
            printk(KERN_ERR "[MODEM_XLOADER_DBG]fail to clear xloader debug memory, ret = %d\n", ret);
        }
    }
#endif

    return ret;
}

int modem_load_save_file(char *filename, void * data, u32 length, u32 max_size)
{
    int ret;
    int len = 0;
    int fd;
    unsigned long old_fs;

    old_fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    if (!sys_access(filename,0)) {
        fd = sys_open(filename,O_RDWR,0660);
        if (fd < 0) {
            printk("[MODEM_LOAD]fail to open file:\n");
            printk("[MODEM_LOAD]%s, fd=%d\n",filename,fd);

            set_fs(old_fs);
            return -1;
        }
    } else {
        fd = sys_open(filename, O_RDWR|O_CREAT, 0660);
        if(fd < 0)
        {
            printk("[MODEM_LOAD]fail to create & open file:\n");
            printk("[MODEM_LOAD]%s, fd=%d\n",filename,fd);

            set_fs(old_fs);
            return -1;
        }
    }

    len = sys_lseek(fd,0,SEEK_END);
    sys_lseek(fd,0,SEEK_SET);

    if ((len+length)> max_size) {
        printk("[MODEM_LOAD]%s len = %d,length = %d,max len = %d\n",filename,len,length,max_size);
        (void)sys_close((u32)fd);
        sys_unlink(filename);

        fd = sys_open(filename, O_RDWR|O_CREAT, 0660);
        if (fd < 0) {
            printk("[MODEM_LOAD]open file failed:\n");
            printk("[MODEM_LOAD]%s, fd=%d\n",filename,fd);

            set_fs(old_fs);
            return -1;
        }
    }

    ret = sys_write(fd,data,length);
    if (ret != length) {
        printk("[MODEM_LOAD]fail to write file:\n");
        printk("[MODEM_LOAD]%s,ret=%d\n",filename,ret);
        (void)sys_close(fd);

        set_fs(old_fs);
        return -1;
    }

    (void)sys_close(fd);
    set_fs(old_fs);
    return 0;
}

/* B5000 xloader boot info save to TCM, AP read fromio to memory, and save to file */
void modem_load_save_xloader(void)
{
#ifdef CONFIG_XLOADER_DBG
    int ret = 0;

    printk(KERN_ERR"*************************** MODEM XLOADER BOOT INFO GET BEGIN ************************** \n");
    if (g_boot_xloader_dbg_memory == NULL) {
        printk(KERN_ERR "  [MODEM_XLOADER_DBG] xloader start success, memory free.\n");
        ret = 0x10;
        goto over;
    }

    memcpy_fromio(g_boot_xloader_dbg_memory, g_modem_load_info.pcie_load_img_virt_addr, MODEM_BOOT_LOAD_SIZE);
    printk(KERN_ERR "  [MODEM_XLOADER_DBG] copy B.TCM to A.memory success.\n");

    ret = modem_load_save_file("/data/hisi_logs/xloader_dbg.bin", g_boot_xloader_dbg_memory,
                               MODEM_BOOT_LOAD_SIZE, MODEM_BOOT_LOAD_SIZE);
    if (ret != 0) {
        printk(KERN_ERR "  [MODEM_XLOADER_DBG] save A.memory to file failed, ret = %d.\n", ret);
        goto over;
    }
    printk(KERN_ERR "  [MODEM_XLOADER_DBG] save A.memory to file /data/hisi_logs/xloader_dbg.bin \n");

over:
    printk(KERN_ERR"**************************** MODEM XLOADER BOOT INFO GET END *************************** \n");
    return;
#endif
}

int bsp_modem_load_init(void)
{
    int ret = 0;
    struct task_struct *modem_load_task = NULL;
    struct platform_device *pdev = NULL;

    sema_init(&g_modem_load_info.msi_cmd_semaphore, 0);
    wakeup_source_init(&g_modem_load_info.load_wakelock, "modem_load_wake_lock");

    modem_load_task = kthread_run(modem_load_thread, NULL, "modem_load_thread");
    if (IS_ERR(modem_load_task)) {
        printk(KERN_ERR"[MODEM_LOAD]fail to create sysfs file, ret = %ld\n", PTR_ERR(modem_load_task));
        return -1;
    }

    /* PCIE启动BAR1发送xloader的空间 */
    g_boot_load_memory = (void *)kzalloc(MODEM_BOOT_LOAD_SIZE, GFP_KERNEL);
    if (g_boot_load_memory == NULL) {
        printk(KERN_ERR "[MODEM_LOAD]fail to kzalloc load memory sapce.\n");
        goto err_free2;
    }

    g_cmd_resp_data = (struct pcie_msi_cmd_resp_data *)kzalloc(sizeof(struct pcie_msi_cmd_resp_data) , GFP_KERNEL);
    if (g_cmd_resp_data == NULL) {
        printk(KERN_ERR "[MODEM_LOAD]fail to kzalloc resp data sapce.\n");
        goto err_free3;
    }

    g_cmd_send_data = (struct pcie_msi_cmd_send_data *)kzalloc(sizeof(struct pcie_msi_cmd_send_data) , GFP_KERNEL);
    if (g_cmd_send_data == NULL) {
        printk(KERN_ERR "[MODEM_LOAD]fail to kzalloc send data sapce.\n");
        goto err_free4;
    }

    pdev = modem_boot_get_device();
    if (pdev == NULL) {
        printk(KERN_ERR "[MODEM_LOAD]fail to get_paltform_device.\n");
        goto err_free4;
    }

    g_dma_img_virt_addr = dma_zalloc_coherent(&pdev->dev, PCIE_IMAGE_DMA_SIZE, (dma_addr_t *)&g_dma_img_phy_addr,
                                              GFP_KERNEL);
    if (g_dma_img_virt_addr == NULL) {
        printk(KERN_ERR"[MODEM_LOAD]: malloc fail\n");
        goto err_free5;
    }

    g_modem_load_info.pcie_dma_virt_addr = g_dma_img_virt_addr;
    g_modem_load_info.pcie_dma_phy_addr = (void *)g_dma_img_phy_addr;
    g_cmd_send_data->ap_addr = g_dma_img_phy_addr;

    return 0;

err_free5:
    kfree(g_cmd_send_data);
    g_cmd_send_data = NULL;
err_free4:
    kfree(g_cmd_resp_data);
    g_cmd_resp_data = NULL;
err_free3:
    kfree(g_boot_load_memory);
    g_boot_load_memory = NULL;
err_free2:

    return ret;

}

int bsp_modem_load_start(void)
{
    int ret = 0;
    int error_ret = 0;

    __pm_stay_awake(&g_modem_load_info.load_wakelock);

    ret = bsp_pcie_boot_init();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to get pcie device dts info, ret = %d\n", ret);
        return ret;
    }

    ret = bsp_pcie_boot_enumerate();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to enum pcie device, ret = %d\n", ret);
        goto error_enumerate;
    }

    ret = bsp_pcie_resource_init();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to init pcie resource, ret = %d\n", ret);
        goto error_enumerate;
    }

    ret = modem_load_get_base_addr();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to get bar addr, ret = %d\n", ret);
        goto error_get_base_addr;
    }

    ret = modem_load_send_xloader();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to send xloader, ret = %d\n", ret);
        goto error_send_xloader;
    }

    ret = modem_xloader_dbg_mem_init();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]xloader dbg memory init fail, ret = %d\n", ret);
        return ret;
    }

    ret = bsp_pcie_receive_msi_request(PCIE_MSI_ID_SYSBOOT, modem_load_msi_int_isr, "boot_msg_msi", NULL);
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to init msi interrupt, ret = %d\n", ret);
        return ret;
    }

    bsp_pcie_boot_notify();

    return 0;

error_send_xloader:
    modem_load_put_base_addr();

error_get_base_addr:
    bsp_pcie_resource_exit();

error_enumerate:
    error_ret = bsp_pcie_boot_driver_uninstall();
    if (error_ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to unregister pcie boot driver, ret = %d\n", error_ret);
    }

    return ret;
}

void bsp_modem_load_stop(void)
{
    int ret = 0;

    bsp_pcie_boot_msi_free(PCIE_MSI_ID_SYSBOOT);

    modem_load_put_base_addr();

    bsp_pcie_resource_exit();

    ret = bsp_pcie_boot_driver_uninstall();
    if (ret) {
        printk(KERN_ERR "[MODEM_LOAD]fail to unregister pcie boot driver, ret = %d\n", ret);
    }
    __pm_relax(&g_modem_load_info.load_wakelock);
}

void bsp_modem_load_thread_hold_enable(void)
{
    int timeout;

    clear_bit(MODEM_LOAD_THREAD_FLAG_BIT_STATE_HALT, &g_modem_load_info.thread_flags);
    set_bit(MODEM_LOAD_THREAD_FLAG_BIT_SIGNAL_HALT, &g_modem_load_info.thread_flags);
    printk(KERN_ERR "[MODEM_LOAD]send modem load thread halt signal\n");
    up(&g_modem_load_info.msi_cmd_semaphore);

    timeout = 300;
    while (!modem_load_get_thread_flag(MODEM_LOAD_THREAD_FLAG_BIT_STATE_HALT)) {
        msleep(10);
        timeout--;
        if (timeout < 0) {
            printk(KERN_ERR "[MODEM_LOAD]wait for load thread halt timeout\n");
            return;
        }
    }
    printk(KERN_ERR "[MODEM_LOAD]modem load thread has halt\n");
}

void bsp_modem_load_thread_hold_disable(void)
{
    clear_bit(MODEM_LOAD_THREAD_FLAG_BIT_SIGNAL_HALT, &g_modem_load_info.thread_flags);
    printk(KERN_ERR "[MODEM_LOAD]clear modem load thread halt signal\n");
}

