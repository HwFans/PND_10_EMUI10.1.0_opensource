#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/delay.h>

#include "pcie_cdev_dbg.h"
#include "pcie_cdev.h"
#include "pcie_modem.h"
#include "mdrv_pcdev.h"
#include "bsp_pcdev.h"
#include <osl_types.h>


#define PCDEV_ENABLE_CB_MAX 32
#define ADP_PCDEV_FILP_INVALID(filp) (IS_ERR_OR_NULL(filp) || !filp->private_data)

struct file* g_pmdm_filp = NULL;

struct adp_pcdev_stat {
    int stat_open_err;
    void* stat_open_last_err;
    int stat_read_err;
    int stat_read_last_err;
    int stat_write_err;
    int stat_write_last_err;
    int stat_ioctl_err;
    int stat_ioctl_last_err;
    int stat_wait_close;
};

struct adp_pcdev_context {
    char* dev_name;
    int is_open;
    atomic_t opt_cnt;
    struct adp_pcdev_stat stat;
};

typedef struct
{
    PCDEV_ENUM_DONE_CB_T enum_done_cbs[PCDEV_ENABLE_CB_MAX];
    PCDEV_DISABLE_CB_T disable_cbs[PCDEV_ENABLE_CB_MAX];
}PCDEV_ENUM_CB_S;

static struct adp_pcdev_context adp_pcdev_ctx[] = {
    {"/dev/pcdev_ctrl",        /*UDI_USB_ACM_CTRL*/        0, {0}, {0}},
    {"/dev/pcdev_ttyGS0",      /*UDI_USB_ACM_AT*/          0, {0}, {0}},
    {"/dev/pcdev_c_shell",     /*UDI_USB_ACM_SHELL*/       0, {0}, {0}},
    {"/dev/pcdev_4g_diag",     /*UDI_USB_ACM_LTE_DIAG*/    0, {0}, {0}},
    {"/dev/pcdev_3g_diag",     /*UDI_USB_ACM_OM*/          0, {0}, {0}},
    {"/dev/pcdev_mdm",         /*UDI_USB_ACM_MODEM*/       0, {0}, {0}},
    {"/dev/pcdev_gps",         /*UDI_USB_ACM_GPS*/         0, {0}, {0}},
    {"/dev/pcdev_a_shell",     /*UDI_USB_ACM_3G_GPS*/      0, {0}, {0}},
    {"/dev/pcdev_err",         /*UDI_USB_ACM_3G_PCVOICE*/  0, {0}, {0}},
    {"/dev/pcdev_voice",       /*UDI_USB_ACM_PCVOICE*/     0, {0}, {0}},
    {"/dev/pcdev_skytone",     /*UDI_USB_ACM_SKYTONE*/     0, {0}, {0}},
    {"/dev/pcdev_agent_nv",    /*UDI_PCDEV_AGENT_NV*/      0, {0}, {0}},
    {"/dev/pcdev_agent_om",    /*UDI_PCDEV_AGENT_OM*/      0, {0}, {0}},
    {"/dev/pcdev_agent_msg",   /*UDI_PCDEV_AGENT_MSG*/     0, {0}, {0}},
    {"/dev/pcdev_appvcom",     /*UDI_PCDEV_APPVCOM*/       0, {0}, {0}},
    {"/dev/pcdev_modem",       /*UDI_PCDEV_MODEM*/         0, {0}, {0}},
    {"/dev/pcdev_pmom",        /*UDI_PCDEV_PMOM*/          0, {0}, {0}},
    {"/dev/pcdev_reserve",     /*UDI_PCDEV_RESERVE*/       0, {0}, {0}},
};


static int stat_pcdev_invalid_devid = 0;
static int stat_pcdev_invalid_filp = 0;
static int g_pcdev_enum_done_cur = 0;
static int g_pcdev_disable_cur = 0;
PCDEV_ENUM_CB_S g_pcdev_enum_ctx;
int g_pcdev_enum_done = 0;


/********************************************************
函数说明：协议栈注册PCIE虚拟串口使能通知回调函数
函数功能:
输入参数：pFunc: PCIE虚拟串口使能回调函数指针
输出参数：无
输出参数：无
返回值  ：0：成功
          1：失败
********************************************************/
unsigned int mdrv_pcdev_reg_enumdonecb(PCDEV_ENUM_DONE_CB_T pFunc)
{
    if (g_pcdev_enum_done_cur >= PCDEV_ENABLE_CB_MAX)
    {
        PCDEV_ERR("pcie cdev enum function already full \n");
        return (unsigned int)(-1);
    }

    if(!pFunc){
        PCDEV_ERR("mdrv_usb_reg_enablecb error");
        return (unsigned int)(-1);
    }

    g_pcdev_enum_ctx.enum_done_cbs[g_pcdev_enum_done_cur] = pFunc;
    g_pcdev_enum_done_cur++;

    if (g_pcdev_enum_done)
    {
        pFunc();
    }

    return 0;
}

void pcie_cdev_notify_enum_done(void)
{
    int i;     

    for(i = 0; i < g_pcdev_enum_done_cur; i++){
        g_pcdev_enum_ctx.enum_done_cbs[i]();
    }

    g_pcdev_enum_done = 1;
    return;
}


unsigned int mdrv_pcdev_reg_disablecb(PCDEV_DISABLE_CB_T pFunc)
{
    if (g_pcdev_disable_cur >= PCDEV_ENABLE_CB_MAX)
    {
        PCDEV_ERR("pcie cdev disable function already full \n");
        return (unsigned int)(-1);
    }

    if(!pFunc){
        PCDEV_ERR("mdrv_pcdev_reg_disablecb error\n");
        return (unsigned int)(-1);
    }

    g_pcdev_enum_ctx.disable_cbs[g_pcdev_disable_cur] = pFunc;
    g_pcdev_disable_cur++;

    return 0;
}

void pcie_cdev_notify_disable(void)
{
    int i;

    for(i = 0; i < g_pcdev_disable_cur; i++){
        g_pcdev_enum_ctx.disable_cbs[i]();
    }

    return;
}

/*****************************************************************************
* 函 数 名  : bsp_pcdev_open
*
* 功能描述  : 打开设备(数据通道)
*
* 输入参数  : dev_id: 设备id
* 输出参数  : 无
* 返 回 值  :
*****************************************************************************/
void *bsp_pcdev_open(u32 dev_id)
{
    mm_segment_t old_fs;
    char* name = NULL;
    struct file* filp = NULL;
    PCDEV_TRACE("in\n");

    if (dev_id >= sizeof(adp_pcdev_ctx) / sizeof(struct adp_pcdev_context)) {
        stat_pcdev_invalid_devid++;
        return NULL;
    }
    name = adp_pcdev_ctx[dev_id].dev_name;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    filp = filp_open(name, O_RDWR, 0);
    set_fs(old_fs);
    if (IS_ERR_OR_NULL(filp)) {
        adp_pcdev_ctx[dev_id].stat.stat_open_err++;
        adp_pcdev_ctx[dev_id].stat.stat_open_last_err = filp;
        return NULL;
    }
    filp->private_data = &adp_pcdev_ctx[dev_id];
    adp_pcdev_ctx[dev_id].is_open = 1;

    if(dev_id == pcdev_mdm){
        g_pmdm_filp = filp;
    }

    return filp;
}

/*****************************************************************************
* 函 数 名  : bsp_pcdev_close
*
* 功能描述  : 关闭设备(数据通道)
*
* 输入参数  : handle: 设备的handle
* 输出参数  : 无
* 返 回 值  : 成功/失败
*****************************************************************************/
int bsp_pcdev_close(void *handle)
{
    mm_segment_t old_fs;
    struct file* filp = (struct file*)handle;
    struct adp_pcdev_context* ctx = NULL;
    struct files_struct *files = NULL;

    PCDEV_TRACE("in\n");

    if (unlikely(ADP_PCDEV_FILP_INVALID(filp))) {
        stat_pcdev_invalid_filp++;
        return -EINVAL;
    }

    files = current->files;
    if(files == NULL){
        return -EINVAL;
    }
    ctx = (struct adp_pcdev_context*)filp->private_data;
    ctx->is_open = 0;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    filp_close(filp, NULL);
    set_fs(old_fs);

    if(filp == g_pmdm_filp){
        g_pmdm_filp = NULL;
    }
    return 0;
}

/*****************************************************************************
* 函 数 名  : bsp_pcdev_write
*
* 功能描述  : 数据写
*
* 输入参数  : handle:  设备的handle
*             buf: 地址
*             size: 大小
* 输出参数  :
*
* 返 回 值  : 完成字节数 或 成功/失败
*****************************************************************************/
int bsp_pcdev_write(void *handle, void *buf, u32 size)
{
    mm_segment_t old_fs;
    struct file* filp = (struct file*)handle;
    struct adp_pcdev_context* ctx = NULL;
    int status;
    loff_t pos = 0;

    if (unlikely(ADP_PCDEV_FILP_INVALID(filp))) {
        stat_pcdev_invalid_filp++;
        return -EINVAL;
    }

    ctx = (struct adp_pcdev_context*)filp->private_data;

    atomic_inc(&ctx->opt_cnt);
    if (unlikely(!ctx->is_open || !(filp->f_path.dentry))) {
        status = -ENXIO;
        goto write_ret;
    }
    old_fs = get_fs();
    set_fs(KERNEL_DS);
    status = (int)pcie_cdev_write(filp, (void __force __user *)buf, size, &pos);
    set_fs(old_fs);

write_ret:
    atomic_dec(&ctx->opt_cnt);
    if (status < 0) {
        ctx->stat.stat_write_err++;
        ctx->stat.stat_write_last_err = status;
    }
    return status;
}

/*****************************************************************************
* 函 数 名  : bsp_pcdev_read
*
* 功能描述  : 数据读
*
* 输入参数  : handle:  设备的handle
*             buf: 地址
*             size: 大小
* 输出参数  :
*
* 返 回 值  : 完成字节数 或 成功/失败
*****************************************************************************/
int bsp_pcdev_read(void *handle, void *buf, u32 size)
{
    struct file* filp = (struct file*)handle;
    struct adp_pcdev_context* ctx = NULL;
    int status;
    loff_t pos = 0;

    if (unlikely(ADP_PCDEV_FILP_INVALID(filp))) {
        stat_pcdev_invalid_filp++;
        /* protect system running, usr often use read in while(1). */
        msleep(10);
        return -EINVAL;
    }

    ctx = (struct adp_pcdev_context*)filp->private_data;

    atomic_inc(&ctx->opt_cnt);
    if (unlikely(!ctx->is_open || !(filp->f_path.dentry))) {
        status = -ENXIO;
        goto read_ret;
    }

    status = pcie_cdev_write(filp, (void __force __user *)buf, size, &pos);


read_ret:
    atomic_dec(&ctx->opt_cnt);
    if (status <= 0) {
        /* protect system running, usr often use read in while(1). */
        msleep(100);
        ctx->stat.stat_read_err++;
        ctx->stat.stat_read_last_err = status;
    }
    return status;
}

/*****************************************************************************
* 函 数 名  : bsp_pcdev_ioctl
*
* 功能描述  : 数据通道属性配置
*
* 输入参数  : handle: 设备的handle
*             u32Cmd: IOCTL命令码
*             pParam: 操作参数
* 输出参数  :
*
* 返 回 值  : 成功/失败
*****************************************************************************/
int bsp_pcdev_ioctl(void *handle, u32 cmd, void *para)
{
    struct file* filp = (struct file*)handle;
    struct adp_pcdev_context* ctx = NULL;
    struct files_struct *files = NULL;
    int status;

    if (unlikely(ADP_PCDEV_FILP_INVALID(filp))) {
        stat_pcdev_invalid_filp++;
        return -EINVAL;
    }
    files = current->files;
    if(files == NULL){
        return -EINVAL;
    }
    ctx = (struct adp_pcdev_context*)filp->private_data;

    atomic_inc(&ctx->opt_cnt);
    if (unlikely(!ctx->is_open || !(filp->f_path.dentry))) {
        status = -ENXIO;
        goto ioctl_ret;
    }

    if(filp == g_pmdm_filp){
    } else{
        status = pcie_cdev_ioctl(filp, (unsigned int)cmd, (uintptr_t)para);
    }

ioctl_ret:
    atomic_dec(&ctx->opt_cnt);
    if (status < 0) {
        ctx->stat.stat_ioctl_err++;
        ctx->stat.stat_ioctl_last_err = status;
    }
    return status;
}

void pcdev_adp_dump(void)
{
    unsigned int i;

    PCDEV_ERR("stat_invalid_devid      :%d\n", stat_pcdev_invalid_devid);
    PCDEV_ERR("stat_invalid_filp       :%d\n", stat_pcdev_invalid_devid);
    for (i = 0; i < sizeof(adp_pcdev_ctx) / sizeof(struct adp_pcdev_context); i++) {
        PCDEV_ERR("==== dump dev:%s ====\n", adp_pcdev_ctx[i].dev_name);
        PCDEV_ERR("is_open             :%d\n", adp_pcdev_ctx[i].is_open);
        PCDEV_ERR("opt_cnt             :%d\n", atomic_read(&adp_pcdev_ctx[i].opt_cnt));
        PCDEV_ERR("stat_open_err       :%d\n", adp_pcdev_ctx[i].stat.stat_open_err);
        PCDEV_ERR("stat_open_last_err  :%lx\n", (uintptr_t)adp_pcdev_ctx[i].stat.stat_open_last_err);
        PCDEV_ERR("stat_read_err       :%d\n", adp_pcdev_ctx[i].stat.stat_read_err);
        PCDEV_ERR("stat_read_last_err  :%d\n", adp_pcdev_ctx[i].stat.stat_read_last_err);
        PCDEV_ERR("stat_write_err      :%d\n", adp_pcdev_ctx[i].stat.stat_write_err);
        PCDEV_ERR("stat_write_last_err :%d\n", adp_pcdev_ctx[i].stat.stat_write_last_err);
        PCDEV_ERR("stat_ioctl_err      :%d\n", adp_pcdev_ctx[i].stat.stat_ioctl_err);
        PCDEV_ERR("stat_ioctl_last_err :%d\n", adp_pcdev_ctx[i].stat.stat_ioctl_last_err);
        PCDEV_ERR("stat_wait_close     :%d\n", adp_pcdev_ctx[i].stat.stat_wait_close);
        PCDEV_ERR("\n");
    }
}


