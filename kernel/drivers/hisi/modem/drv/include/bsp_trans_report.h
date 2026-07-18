#ifndef __BSP_TRANS_REPORT_H__
#define __BSP_TRANS_REPORT_H__

/* get pkt info in each point */
enum trans_report_type
{
    trans_type_spe_dl = 0,
    trans_type_spe_ul = 1,
    trans_type_ipf_dl = 2,
    trans_type_ipf_ul = 3,
    trans_type_usb_tx = 4,
    trans_type_usb_tx_complete = 5,
    trans_type_usb_rx = 6,
    trans_type_weth_rx = 7,
    trans_type_weth_tx = 8,
    trans_type_max
};

enum trans_report_msg_type
{
    /* msgid for trans debug info for hids */
    TRANS_MSGID_MAA = 0x9f383331,
    TRANS_MSGID_SPE,
    TRANS_MSGID_WAN,
    TRANS_MSGID_WETH,
    TRANS_MSGID_PCDEV,
    TRANS_MSGID_GMAC,
    TRANS_MSGID_USB,
    TRANS_MSGID_WETH_RC,
    /* msgid for trans pkt info */
    TRANS_PKT_MSGID_BASE = 0x9f383340,
    TRANS_PKT_MSGID_MAX = 0x9f383350,
};

struct trans_report_pkt_info
{
    unsigned short l3_version;
    unsigned short l4_protocol;
    unsigned int l3_id;
    unsigned int l4_seq;
    unsigned int l4_ack;
    unsigned int time_stamp;
};

struct weth_hids_trans_open_msg {
    unsigned short en_type;
    unsigned short enable;
};

#ifdef CONFIG_BALONG_TRANS_REPORT
void bsp_trans_report_mark_pkt_info(unsigned long long maa_addr, enum trans_report_type trans_type, bool is_skb, bool is_cache);
void bsp_trans_report_set_time(void);
void bsp_trans_report_enable_by_type(enum trans_report_type trans_type, int enable);

#else
static inline void bsp_trans_report_mark_pkt_info(unsigned long long maa_addr, enum trans_report_type trans_type, bool is_skb, bool is_cache)
{
    return;
}
static inline void bsp_trans_report_set_time(void)
{
    return;
}
static inline void bsp_trans_report_enable_by_type(enum trans_report_type trans_type, int enable)
{
    return;
}

#endif


#endif
