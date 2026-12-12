// SPDX-License-Identifier: GPL-2.0
/*
 * External (out-of-tree) build of the i.MX8 ISI driver: core, capture and m2m in one module.
 * The in-kernel driver stays built in; device-tree nodes named with the "-ext" compatibles
 * bind here instead. Drivers are registered in the same order the built-in ones are.
 */
#include <linux/module.h>
#include <linux/platform_device.h>

extern struct platform_driver mxc_isi_driver;
extern struct platform_driver isi_cap_driver;
extern struct platform_driver isi_m2m_driver;

static struct platform_driver * const isi_ext_drivers[] = {
	&mxc_isi_driver,
	&isi_cap_driver,
	&isi_m2m_driver,
};

static int __init isi_ext_init(void)
{
	return platform_register_drivers(isi_ext_drivers, ARRAY_SIZE(isi_ext_drivers));
}
module_init(isi_ext_init);

static void __exit isi_ext_exit(void)
{
	platform_unregister_drivers(isi_ext_drivers, ARRAY_SIZE(isi_ext_drivers));
}
module_exit(isi_ext_exit);

MODULE_DESCRIPTION("IMX8 ISI ext driver (panic interrupt left off), test build");
MODULE_LICENSE("GPL");
