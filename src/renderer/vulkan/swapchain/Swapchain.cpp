#include "Swapchain.hpp"
#include "core/logger.hpp"

void Swapchain::create() {
    // Select format and presentMode from available formats and present modes.
    VkSurfaceFormatKHR format = context.swapchainSupportDetails.formats[0];
    for (auto x : context.swapchainSupportDetails.formats) {
        if (x.format == VK_FORMAT_B8G8R8A8_SRGB && x.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            format = x;
            break;
        }
    }
    // Every device that have present queue got support for FIFO present mode.
    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
    for (auto x : context.swapchainSupportDetails.presentModes) {
        if (x == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = x;
            break;
        }
    }

    VkExtent2D extent = context.swapchainSupportDetails.capabilities.currentExtent;
    extent.height = context.platform.height;
    extent.width = context.platform.width;

    uint32_t imageCount = context.swapchainSupportDetails.capabilities.minImageCount + 1;
    if (context.swapchainSupportDetails.capabilities.maxImageCount != 0 && imageCount > context.swapchainSupportDetails.capabilities.maxImageCount) {
        imageCount = context.swapchainSupportDetails.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = context.surface;
    createInfo.presentMode = presentMode;
    createInfo.imageFormat = format.format;
    createInfo.imageColorSpace = format.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.minImageCount = imageCount;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.preTransform = context.swapchainSupportDetails.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (context.queueFamilyIndices.graphicsFamily == context.queueFamilyIndices.presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        createInfo.queueFamilyIndexCount = 0;
        createInfo.pQueueFamilyIndices = NULL;
    } else {
        uint32_t indices[] = {static_cast<uint32_t>(context.queueFamilyIndices.graphicsFamily), static_cast<uint32_t>(context.queueFamilyIndices.presentFamily)};
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = indices;
    }

    if (vkCreateSwapchainKHR(context.device, &createInfo, NULL, &context.swapchain) != VK_SUCCESS) {
        logger.error("Failed to create swapchain");
    }

    // Get swapchain images and create image views for them.
    uint32_t swapchainImageCount = 0;
    vkGetSwapchainImagesKHR(context.device, context.swapchain, &swapchainImageCount, NULL);
    context.swapchainImages = std::vector<VkImage>(swapchainImageCount);
    vkGetSwapchainImagesKHR(context.device, context.swapchain, &swapchainImageCount, context.swapchainImages.data());

    context.swapchainImageFormat = format.format;
    context.swapchainImageExtent = extent;
    context.swapchainImageViews = std::vector<VkImageView>(swapchainImageCount);
    for (uint32_t i = 0; i < swapchainImageCount; i++)
        createImageView(context, &context.swapchainImageViews[i], context.swapchainImages[i], context.swapchainImageFormat, 1, VK_IMAGE_ASPECT_COLOR_BIT);
}

void Swapchain::cleanup() {
    for (const auto imageView : context.swapchainImageViews) {
        vkDestroyImageView(context.device, imageView, nullptr);
    }

    vkDestroySwapchainKHR(context.device, context.swapchain, NULL);
}