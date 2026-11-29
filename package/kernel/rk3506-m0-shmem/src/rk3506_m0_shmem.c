// SPDX-License-Identifier: GPL-2.0
// rk3506_m0_shmem.c - userspace window onto the A7<->M0 shared memory
//
// Copyright (c) 2026 OpenWrt
//
// The RK3506 Cortex-M0 firmware and Linux exchange data through a DDR
// region reserved via /reserved-memory (no-map).  The M0 accesses it by
// physical address; this driver exposes it to Linux userspace as
// /dev/m0shmem, an mmap()-able window with its size in a sysfs attribute.
//
// Device tree:
//
//	reserved-memory {
//		m0_shmem: m0-shmem@1ff00000 {
//			reg = <0x1ff00000 0x100000>;
//			no-map;
//		};
//	};
//
//	m0_shmem_dev: m0-shmem {
//		compatible = "rockchip,rk3506-m0-shmem";
//		memory-region = <&m0_shmem>;
//	};
//
// Layout inside the window is a firmware<->Linux contract; with the
// nvitya smoke-test firmware only the M0 side must be extended to use it.

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/io.h>
#include <linux/mm.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/fs.h>

struct m0_shmem {
	phys_addr_t		phys;
	size_t			size;
	void __iomem		*vaddr;	/* cached kernel view, optional */
};

static struct m0_shmem *g_shmem;	/* single instance */

static int m0_shmem_open(struct inode *inode, struct file *filp)
{
	if (!g_shmem)
		return -ENODEV;
	filp->private_data = g_shmem;
	return 0;
}

static int m0_shmem_mmap(struct file *filp, struct vm_area_struct *vma)
{
	struct m0_shmem *mem = filp->private_data;
	unsigned long len = vma->vm_end - vma->vm_start;

	if (len > mem->size)
		return -EINVAL;
	if (vma->vm_pgoff != 0)
		return -EINVAL;		/* the whole window, from its start */

	/* Reserved no-map RAM: map by PFN, struct page does not exist.
	 * Noncached, not writecombine: the cross-core protocol relies on
	 * store ordering (tx_cmd/tx_data before the tx_seq bump), and
	 * the traffic is a few words, so uncached costs nothing. */
	vma->vm_flags |= VM_IO | VM_PFNMAP | VM_DONTEXPAND | VM_DONTDUMP;
	vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);

	return remap_pfn_range(vma, vma->vm_start, mem->phys >> PAGE_SHIFT,
			       len, vma->vm_page_prot);
}

static ssize_t size_show(struct device *dev, struct device_attribute *attr,
			 char *buf)
{
	struct m0_shmem *mem = g_shmem;

	if (!mem)
		return -ENODEV;
	return sysfs_emit(buf, "%pa %zu\n", &mem->phys, mem->size);
}
static DEVICE_ATTR_RO(size);

static const struct file_operations m0_shmem_fops = {
	.owner		= THIS_MODULE,
	.open		= m0_shmem_open,
	.mmap		= m0_shmem_mmap,
	.llseek		= generic_file_llseek,
};

static struct miscdevice m0_shmem_misc = {
	.minor		= MISC_DYNAMIC_MINOR,
	.name		= "m0shmem",
	.fops		= &m0_shmem_fops,
};

static int m0_shmem_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct device_node *rmem_np;
	struct resource res;
	struct m0_shmem *mem;
	int ret;

	if (g_shmem)
		return -EBUSY;

	rmem_np = of_parse_phandle(np, "memory-region", 0);
	if (!rmem_np) {
		dev_err(&pdev->dev, "missing memory-region\n");
		return -EINVAL;
	}

	ret = of_address_to_resource(rmem_np, 0, &res);
	of_node_put(rmem_np);
	if (ret) {
		dev_err(&pdev->dev, "memory-region has no address\n");
		return ret;
	}

	mem = devm_kzalloc(&pdev->dev, sizeof(*mem), GFP_KERNEL);
	if (!mem)
		return -ENOMEM;

	mem->phys = res.start;
	mem->size = resource_size(&res);

	ret = misc_register(&m0_shmem_misc);
	if (ret)
		return ret;

	ret = device_create_file(&pdev->dev, &dev_attr_size);
	if (ret) {
		misc_deregister(&m0_shmem_misc);
		return ret;
	}

	g_shmem = mem;
	platform_set_drvdata(pdev, mem);

	dev_info(&pdev->dev, "M0 shared memory window: %pa-%pa (%zu KiB) -> /dev/m0shmem\n",
		 &res.start, &res.end, mem->size >> 10);

	return 0;
}

static int m0_shmem_remove(struct platform_device *pdev)
{
	device_remove_file(&pdev->dev, &dev_attr_size);
	misc_deregister(&m0_shmem_misc);
	g_shmem = NULL;
	return 0;
}

static const struct of_device_id m0_shmem_match[] = {
	{ .compatible = "rockchip,rk3506-m0-shmem" },
	{ },
};
MODULE_DEVICE_TABLE(of, m0_shmem_match);

static struct platform_driver m0_shmem_driver = {
	.probe		= m0_shmem_probe,
	.remove		= m0_shmem_remove,
	.driver		= {
		.name	= "rk3506-m0-shmem",
		.of_match_table = m0_shmem_match,
	},
};
module_platform_driver(m0_shmem_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("RK3506 Cortex-M0 shared memory userspace window");
