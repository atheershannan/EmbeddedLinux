#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>

static void print_props(struct device *dev, const char *where)
{
	struct device_node *np = dev->of_node;
	u32 ac = 0, sc = 0;

	of_property_read_u32(np, "#address-cells", &ac);
	of_property_read_u32(np, "#size-cells", &sc);
	dev_info(dev, "%s: node=%pOF #address-cells=%u #size-cells=%u my-bool-prop=%s\n",
		 where, np, ac, sc,
		 of_property_read_bool(np, "my-bool-prop") ? "true" : "false");
}

static int mynode_probe(struct platform_device *pdev)
{
	print_props(&pdev->dev, "probe");
	return 0;
}

static void mynode_remove(struct platform_device *pdev)
{
	print_props(&pdev->dev, "remove");
}

static const struct of_device_id mynode_of_match[] = {
	{ .compatible = "logtel,mynode" },
	{ }
};
MODULE_DEVICE_TABLE(of, mynode_of_match);

static struct platform_driver mynode_driver = {
	.probe  = mynode_probe,
	.remove = mynode_remove,
	.driver = {
		.name = "mynode",
		.of_match_table = mynode_of_match,
	},
};
module_platform_driver(mynode_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("DT platform driver exercise");
