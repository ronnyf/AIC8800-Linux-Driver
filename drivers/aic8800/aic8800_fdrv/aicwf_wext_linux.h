
struct scanu_result_wext{
	struct list_head scanu_re_list;
	struct cfg80211_bss *bss;
	struct scanu_result_ind *ind;
	u32_l *payload;
};

void aicwf_set_wireless_ext( struct net_device *ndev, struct rwnx_hw *rwnx_hw);
/* Free every queued WEXT scan result and drop its cfg80211_bss ref. */
void aicwf_wext_scanre_drain(struct rwnx_hw *rwnx_hw);
void aicwf_scan_complete_event(struct net_device *dev);

