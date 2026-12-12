#include "setup_vk.h"

static VkBool32
cmp(char *s, char *ss)
{
    while (*s != '\0')
        if (*s++ != *ss++)
            return VK_FALSE;

    return *ss == '\0' ? VK_TRUE : VK_FALSE;
}

short int
get_info(INFO **vk_info, HINSTANCE *mHdl, HWND *mWndHdl)
{
    unsigned int i, j;
    uint32_t n;
    VkBool32 b;
    VkExtensionProperties *ext_prop;
    VkInstance inst;
    VkPhysicalDevice *devs;
    VkSurfaceKHR surf;
    VkQueueFamilyProperties *queue_prop;
    VkSurfaceFormatKHR *surf_formats;
    VkSurfaceCapabilitiesKHR surf_prop;

    char *ext[] = { "VK_KHR_surface", "VK_KHR_win32_surface" };

    vkEnumerateInstanceExtensionProperties(NULL, &n, NULL);
    ext_prop = (VkExtensionProperties *)calloc((size_t)n, sizeof(VkExtensionProperties));
    vkEnumerateInstanceExtensionProperties(NULL, &n, ext_prop);

    for (i = 0; i < 2; i++)
    {
        b = VK_FALSE;
        for (j = 0; j < n; j++)
            if ((b = cmp(ext[i], ext_prop[j].extensionName)))
                break;

        if (!b)
            return -1;
    }

    VkApplicationInfo app_inf =
    {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_MAKE_VERSION(1, 0, 0)
    };

    VkInstanceCreateInfo inst_inf =
    {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_inf,
        .enabledExtensionCount = 2,
        .ppEnabledExtensionNames = ext
    };

    if (vkCreateInstance(&inst_inf, NULL, &inst))
        return -1;

    vkEnumeratePhysicalDevices(inst, &n, NULL);
    devs = (VkPhysicalDevice *)calloc((size_t)n, sizeof(VkPhysicalDevice));
    vkEnumeratePhysicalDevices(inst, &n, devs);

    // select videocard
    b = VK_FALSE;
    VkPhysicalDeviceProperties dev_prop;
    for (i = 0; i < n; i++)
    {
        vkGetPhysicalDeviceProperties(devs[i], &dev_prop);

        if ((dev_prop.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) || \
            (dev_prop.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU))
        {
            if (!b)
            {
                b = VK_TRUE;
                (*vk_info) -> physical_dev_n = i;
                (*vk_info) -> api_ver = dev_prop.apiVersion;
                continue;
            }

            if (dev_prop.apiVersion > (*vk_info) -> api_ver)
            {
                (*vk_info) -> physical_dev_n = i;
                (*vk_info) -> api_ver = dev_prop.apiVersion;
            }
        }
    }

    if (!b)
        return -1;

    VkWin32SurfaceCreateInfoKHR surf_inf =
    {
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = *mHdl,
        .hwnd = *mWndHdl
    };
    
    if (vkCreateWin32SurfaceKHR(inst, &surf_inf, NULL, &surf))
        return -1;

    vkGetPhysicalDeviceQueueFamilyProperties(devs[(*vk_info) -> physical_dev_n], &n, NULL);
    queue_prop = (VkQueueFamilyProperties *)calloc((size_t)n, sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(devs[(*vk_info) -> physical_dev_n], &n, queue_prop);

    // select queue family
    b = VK_FALSE;
    for (i = 0; i < n; i++)
    {
        if (queue_prop[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
            vkGetPhysicalDeviceSurfaceSupportKHR(devs[(*vk_info) -> physical_dev_n], i, surf, &b);

        if (b)
        {
            (*vk_info) -> queue_family_n = i;
            break;
        }
    }

    if (!b)
        return -1;

    vkGetPhysicalDeviceSurfaceFormatsKHR(devs[(*vk_info) -> physical_dev_n], surf, &n, NULL);
    surf_formats = (VkSurfaceFormatKHR *)calloc((size_t)n, sizeof(VkSurfaceFormatKHR));
    vkGetPhysicalDeviceSurfaceFormatsKHR(devs[(*vk_info) -> physical_dev_n], surf, &n, surf_formats);

    // get VkFormat
    b = VK_FALSE;
    for (i = 0; i < n; i++)
    {
        if (surf_formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            (*vk_info) -> images_format = surf_formats[i].format;
            b = VK_TRUE;
            break;
        }
    }

    if (!b)
        return -1;

    // number of swapchain images
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devs[(*vk_info) -> physical_dev_n], surf, &surf_prop))
        return -1;

    if (surf_prop.minImageCount < 2)
        return -2;

    (*vk_info) -> images_n = surf_prop.maxImageCount > 2 ? 3 : 2;

    vkDestroySurfaceKHR(inst, surf, NULL);
    vkDestroyInstance(inst, NULL);

    free((void *)ext_prop);
    free((void *)devs);
    free((void *)queue_prop);
    free((void *)surf_formats);

    return 0;
}
