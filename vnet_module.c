#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

static int __init test_module_init(void) {
    printk(KERN_INFO "MyVirtNet: Test module loaded successfully!\n");
    return 0;
}

static void __exit test_module_exit(void) {
    printk(KERN_INFO "MyVirtNet: Test module unloaded.\n");
}

module_init(test_module_init);
module_exit(test_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kirill Myakotin");
MODULE_DESCRIPTION("A simple test kernel module");