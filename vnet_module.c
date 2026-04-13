#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/ip.h>
#include <linux/icmp.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/inet.h> 

static struct net_device *my_vnet_dev;
static char my_ip_str[16] = "10.0.0.5";
static __be32 my_ip_addr; 

static netdev_tx_t my_xmit(struct sk_buff *skb, struct net_device *dev) {
    struct iphdr *iph;
    struct icmphdr *icmph;
    __be32 tmp_ip;
    int ip_hl; // Длина IP-заголовка

    iph = ip_hdr(skb);
    if (!iph) goto drop;

    if (iph->protocol == IPPROTO_ICMP && iph->daddr == my_ip_addr) {
        icmph = icmp_hdr(skb);

        if (icmph->type == ICMP_ECHO) {
            // Считаем длину IP заголовка (ihl — это кол-во 32-битных слов, поэтому * 4)
            ip_hl = iph->ihl * 4;

            // Разворачиваем IP
            tmp_ip = iph->saddr;
            iph->saddr = iph->daddr;
            iph->daddr = tmp_ip;

            icmph->type = ICMP_ECHOREPLY;

            // ПЕРЕСЧЕТ СУММ
            icmph->checksum = 0;
            // Здесь мы используем (skb->len - ip_hl) — это чистый размер ICMP данных
            icmph->checksum = ip_compute_csum((unsigned char *)icmph, skb->len - ip_hl);
            
            iph->check = 0;
            iph->check = ip_fast_csum((unsigned char *)iph, iph->ihl);

            // Отправляем обратно
            skb->protocol = eth_type_trans(skb, dev);
            skb->ip_summed = CHECKSUM_NONE;
            skb->pkt_type = PACKET_HOST;
            
            netif_rx(skb);

            dev->stats.rx_packets++;
            dev->stats.rx_bytes += skb->len;
            return NETDEV_TX_OK; 
        }
    }

drop:
    dev_kfree_skb(skb);
    dev->stats.tx_packets++; 
    return NETDEV_TX_OK;
}

static const struct net_device_ops my_ops = {
    .ndo_start_xmit = my_xmit,
};

static ssize_t proc_read(struct file *file, char __user *buf, size_t count, loff_t *ppos) {
    char out[32];
    int len = sprintf(out, "%s\n", my_ip_str);
    return simple_read_from_buffer(buf, count, ppos, out, len);
}

static ssize_t proc_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos) {
    if (count > 15) return -EINVAL;
    if (copy_from_user(my_ip_str, buf, count)) return -EFAULT;
    my_ip_str[count-1] = '\0';
    
    in4_pton(my_ip_str, -1, (u8 *)&my_ip_addr, -1, NULL);
    
    printk(KERN_INFO "MyVNet: IP target set to %pI4\n", &my_ip_addr);
    return count;
}

static const struct proc_ops my_proc_ops = {
    .proc_read = proc_read,
    .proc_write = proc_write,
};

static int __init my_vnet_init(void) {
    my_vnet_dev = alloc_netdev(0, "myvirt%d", NET_NAME_UNKNOWN, ether_setup);
    my_vnet_dev->netdev_ops = &my_ops;
    my_vnet_dev->flags |= IFF_NOARP;

    in4_pton(my_ip_str, -1, (u8 *)&my_ip_addr, -1, NULL);

    if (register_netdev(my_vnet_dev)) {
        free_netdev(my_vnet_dev);
        return -1;
    }

    proc_create("my_virt_ip", 0666, NULL, &my_proc_ops);
    return 0;
}

static void __exit my_vnet_exit(void) {
    remove_proc_entry("my_virt_ip", NULL);
    unregister_netdev(my_vnet_dev);
    free_netdev(my_vnet_dev);
}

module_init(my_vnet_init);
module_exit(my_vnet_exit);
MODULE_LICENSE("GPL");