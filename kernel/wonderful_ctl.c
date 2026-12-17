// SPDX-License-Identifier: GPL-2.0
/*
 * Root-only prctl supercall for Wonderful Kernel metadata and ACPM voltage
 * control. Exposes build metadata and voltage controls strictly to UID 0 +
 * CAP_SYS_ADMIN without creating detectable /sys/kernel/wonderful or /proc
 * entries visible to unprivileged applications.
 */
#include <linux/capability.h>
#include <linux/cred.h>
#include <linux/errno.h>
#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/uidgid.h>
#include <linux/wonderful_ctl.h>

#if __has_include("wonderful_build_info.h")
#include "wonderful_build_info.h"
#endif

#ifndef WONDERFUL_BUILD_INFO_STR
#define WONDERFUL_BUILD_INFO_STR \
	"version=2.3.1\n" \
	"channel=experimental\n" \
	"developer=Phapoom Saksri (blueskychan-dev)\n" \
	"device=zumapro\n" \
	"variant=KSUN-SUSFS-NM-KVM\n"
#endif

#define WONDERFUL_MAX_IOBUF	16384

static const struct wonderful_fvmap_ops *fvmap_ops;

void wonderful_register_fvmap_ops(const struct wonderful_fvmap_ops *ops)
{
	WRITE_ONCE(fvmap_ops, ops);
}
EXPORT_SYMBOL_GPL(wonderful_register_fvmap_ops);

static long copy_str_to_user(const char *src, size_t len,
			     char __user *ubuf, size_t ulen)
{
	size_t out_len;

	if (!ubuf || ulen == 0)
		return -EINVAL;

	out_len = min(len, ulen - 1);
	if (copy_to_user(ubuf, src, out_len))
		return -EFAULT;
	if (put_user('\0', ubuf + out_len))
		return -EFAULT;

	return (long)out_len;
}

long wonderful_handle_prctl(unsigned long cmd, unsigned long arg1,
			    unsigned long arg2, unsigned long arg3)
{
	const struct wonderful_fvmap_ops *ops;
	char domain[32];
	char *kbuf;
	ssize_t n;
	size_t cap;
	int actual = 0;
	int rc;

	if (!uid_eq(current_uid(), GLOBAL_ROOT_UID) || !capable(CAP_SYS_ADMIN))
		return -EINVAL;

	switch (cmd) {
	case WONDERFUL_CMD_PING:
		return WONDERFUL_PING_REPLY;

	case WONDERFUL_CMD_BUILD_INFO:
		return copy_str_to_user(WONDERFUL_BUILD_INFO_STR,
					sizeof(WONDERFUL_BUILD_INFO_STR) - 1,
					(char __user *)arg1, (size_t)arg2);

	case WONDERFUL_CMD_VOLT_LIST:
	case WONDERFUL_CMD_VOLT_GET_ALL:
		ops = READ_ONCE(fvmap_ops);
		if (!ops)
			return -ENODEV;
		cap = min_t(size_t, (size_t)arg2, WONDERFUL_MAX_IOBUF);
		if (cap < 2)
			return -EINVAL;
		kbuf = kzalloc(cap, GFP_KERNEL);
		if (!kbuf)
			return -ENOMEM;
		if (cmd == WONDERFUL_CMD_VOLT_LIST)
			n = ops->list_domains ? ops->list_domains(kbuf, cap) : -ENODEV;
		else
			n = ops->get_all_margins ? ops->get_all_margins(kbuf, cap) : -ENODEV;
		if (n >= 0)
			n = copy_str_to_user(kbuf, (size_t)n, (char __user *)arg1, (size_t)arg2);
		kfree(kbuf);
		return n;

	case WONDERFUL_CMD_VOLT_SET:
		ops = READ_ONCE(fvmap_ops);
		if (!ops || !ops->set_margin)
			return -ENODEV;
		if (strncpy_from_user(domain, (const char __user *)arg1, sizeof(domain) - 1) <= 0)
			return -EFAULT;
		domain[sizeof(domain) - 1] = '\0';
		rc = ops->set_margin(domain, (int)(long)arg2, &actual);
		if (rc < 0)
			return rc;
		if (arg3 && put_user(actual, (int __user *)arg3))
			return -EFAULT;
		return 0;

	case WONDERFUL_CMD_FV_TABLE:
		ops = READ_ONCE(fvmap_ops);
		if (!ops || !ops->get_fv_table)
			return -ENODEV;
		if (strncpy_from_user(domain, (const char __user *)arg1, sizeof(domain) - 1) <= 0)
			return -EFAULT;
		domain[sizeof(domain) - 1] = '\0';
		cap = min_t(size_t, (size_t)arg3, WONDERFUL_MAX_IOBUF);
		if (cap < 2)
			return -EINVAL;
		kbuf = kzalloc(cap, GFP_KERNEL);
		if (!kbuf)
			return -ENOMEM;
		n = ops->get_fv_table(domain, kbuf, cap);
		if (n >= 0)
			n = copy_str_to_user(kbuf, (size_t)n, (char __user *)arg2, (size_t)arg3);
		kfree(kbuf);
		return n;

	default:
		return -EINVAL;
	}
}
