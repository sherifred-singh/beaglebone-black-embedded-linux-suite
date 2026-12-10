/**
 * @file param_module.c
 * @brief BeagleBone Black Kernel Module with Dynamic Parameters and Sysfs Nodes
 * @details Demonstrates receiving command-line arguments during module insertion
 *          (insmod) and exposing parameters as read/write files under
 *          /sys/module/<module_name>/parameters/.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/moduleparam.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("S. Sherifred Singh");
MODULE_DESCRIPTION("Kernel Module with Configurable Parameters & Sysfs");
MODULE_VERSION("1.0");

/* Module parameters with defaults */
static int delay_sec = 5;
module_param(delay_sec, int, 0644);
MODULE_PARM_DESC(delay_sec, "Polling or execution delay interval in seconds (Default: 5)");

static int repeat_count = 3;
module_param(repeat_count, int, 0644);
MODULE_PARM_DESC(repeat_count, "Number of cycle iterations (Default: 3)");

static char dev_name[32] = "BBB-NODE-01";
module_param_string(dev_name, dev_name, sizeof(dev_name), 0644);
MODULE_PARM_DESC(dev_name, "Assigned device identification tag (Default: BBB-NODE-01)");

static int __init param_module_init(void)
{
    int i;
    pr_info("============================================================\n");
    pr_info("param_module: Loaded with parameters:\n");
    pr_info("  -> Device Name:  %s\n", dev_name);
    pr_info("  -> Delay Sec:    %d\n", delay_sec);
    pr_info("  -> Repeat Count: %d\n", repeat_count);
    pr_info("============================================================\n");

    for (i = 1; i <= repeat_count; i++) {
        pr_info("param_module: [Iteration %d/%d] Active device: %s\n", i, repeat_count, dev_name);
    }

    return 0;
}

static void __exit param_module_exit(void)
{
    pr_info("param_module: Module unloaded. Final state: Device=%s, Delay=%ds\n",
            dev_name, delay_sec);
}

module_init(param_module_init);
module_exit(param_module_exit);
