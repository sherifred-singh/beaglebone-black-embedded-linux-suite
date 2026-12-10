/**
 * @file hello_module.c
 * @brief BeagleBone Black Hello World Loadable Kernel Module (LKM)
 * @details Basic Linux kernel space module executing in Ring 0. Demonstrates
 *          kernel lifecycle management via module_init() and module_exit().
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("S. Sherifred Singh");
MODULE_DESCRIPTION("BeagleBone Black Introductory Loadable Kernel Module");
MODULE_VERSION("1.0");

static int __init hello_module_init(void)
{
    pr_info("============================================================\n");
    pr_info("hello_module: Initialized in Ring 0 Kernel Space\n");
    pr_info("hello_module: Target Platform: TI AM3358 (ARM Cortex-A8)\n");
    pr_info("============================================================\n");
    return 0;
}

static void __exit hello_module_exit(void)
{
    pr_info("hello_module: Unloaded from Linux kernel. Goodbye!\n");
}

module_init(hello_module_init);
module_exit(hello_module_exit);
