/* One bounded, process-isolated Vulkan WSI diagnostic. No game code or assets. */
#define VK_USE_PLATFORM_ANDROID_KHR 1
#include <vulkan/vulkan.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

enum { MAX_IMAGES=16, FRAME_COUNT=2 };
#define NOT_CALLED INT32_MIN
#define NS_10S UINT64_C(10000000000)
#define NS_20S UINT64_C(20000000000)
#if !defined(__x86_64__)
#error This runtime trial is x86_64 only
#endif

static ANativeWindow *window;
static VkInstance instance;
static VkSurfaceKHR surface;
static VkPhysicalDevice physical;
static VkDevice device;
static VkQueue queue;
static VkSwapchainKHR swapchain;
static VkRenderPass render_pass;
static VkCommandPool pool;
static VkExtent2D extent;
static VkFormat format;
static uint32_t image_count, queue_family, api_version;
static VkImage images[MAX_IMAGES];
static VkImageView views[MAX_IMAGES];
static VkFramebuffer framebuffers[MAX_IMAGES];
static VkSemaphore acquired[FRAME_COUNT], rendered[FRAME_COUNT];
static VkFence fences[FRAME_COUNT], present_fences[FRAME_COUNT];
static VkCommandBuffer commands[FRAME_COUNT];
static int attempted_generation,active_generation,retired_generation,ready,frame_complete,terminal;

static const char *truth(int x) { return x?"true":"false"; }

static int has_ext(const VkExtensionProperties *list,uint32_t count,const char *name) {
    for(uint32_t i=0;i<count;i++) if(!strcmp(list[i].extensionName,name)) return 1;
    return 0;
}

JNIEXPORT jstring JNICALL
Java_org_blacklab_retireprobe_PresentProbe_openNative(JNIEnv *env,jclass cls,jobject jsurface,
                                                       jint width,jint height,jint uid,jint pid,jint generation) {
    (void)cls;
    const char *stage="identity";
    VkResult result=VK_ERROR_INITIALIZATION_FAILED;
    int uid_match=getuid()==(uid_t)uid, pid_match=getpid()==(pid_t)pid;
    int window_owned=0, graphics_present=0, fifo=0, alpha=0;
    int window_width=0,window_height=0;
    VkColorSpaceKHR color_space=(VkColorSpaceKHR)-1;
    VkSurfaceCapabilitiesKHR caps={0};
    uint32_t loader_version=0,ext_count=0;
    int caps2=0,surface_maintenance=0,device_maintenance=0,swapchain_ext=0;
    int instance_extensions_observed=0,device_extensions_observed=0,feature_observed=0;
    int feature_supported=0,feature_enabled=0;
    VkExtensionProperties exts[256];
    VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT maintenance={
        .sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT};
    const char *instance_exts[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
        VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME};
    const char *device_exts[]={VK_KHR_SWAPCHAIN_EXTENSION_NAME,VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME};
#define TRY(name,call) do { stage=(name); result=(call); if(result!=VK_SUCCESS) goto done; } while(0)
#define NEED(name,test) do { stage=(name); if(!(test)){result=VK_ERROR_INITIALIZATION_FAILED;goto done;} } while(0)
    NEED("identity",!terminal&&!ready&&generation>=1&&generation<=2
         &&generation==retired_generation+1&&attempted_generation==retired_generation
         &&uid_match&&pid_match&&sizeof(void*)==8);
    attempted_generation=generation;active_generation=generation;frame_complete=0;
    window=ANativeWindow_fromSurface(env,jsurface);
    window_owned=window!=NULL;
    NEED("native_window",window_owned);
    window_width=ANativeWindow_getWidth(window); window_height=ANativeWindow_getHeight(window);
    NEED("window_extent",width>=96&&height>=96&&width<=4096&&height<=4096
         &&window_width==width&&window_height==height);
    TRY("loader_version",vkEnumerateInstanceVersion(&loader_version));
    NEED("loader_version",loader_version>=VK_API_VERSION_1_1);
    TRY("instance_extension_count",vkEnumerateInstanceExtensionProperties(NULL,&ext_count,NULL));
    NEED("instance_extension_count",ext_count>0&&ext_count<=256);
    TRY("instance_extensions",vkEnumerateInstanceExtensionProperties(NULL,&ext_count,exts));
    instance_extensions_observed=1;
    caps2=has_ext(exts,ext_count,instance_exts[2]);
    surface_maintenance=has_ext(exts,ext_count,instance_exts[3]);
    NEED("instance_maintenance_extensions",has_ext(exts,ext_count,instance_exts[0])
         &&has_ext(exts,ext_count,instance_exts[1])&&caps2&&surface_maintenance);
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName="BLACK synthetic WSI retirement",.apiVersion=VK_API_VERSION_1_1};
    VkInstanceCreateInfo ici={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,
        .enabledExtensionCount=4,.ppEnabledExtensionNames=instance_exts};
    TRY("instance",vkCreateInstance(&ici,NULL,&instance));
    VkAndroidSurfaceCreateInfoKHR sci={.sType=VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,
        .window=window};
    TRY("android_surface",vkCreateAndroidSurfaceKHR(instance,&sci,NULL,&surface));
    uint32_t count=0;
    VkPhysicalDevice devices[32];
    TRY("physical_count",vkEnumeratePhysicalDevices(instance,&count,NULL));
    NEED("physical_count",count>0&&count<=32);
    TRY("physical_devices",vkEnumeratePhysicalDevices(instance,&count,devices));
    for(uint32_t i=0;i<count&&physical==VK_NULL_HANDLE;i++){
        uint32_t qcount=0;
        VkQueueFamilyProperties qp[128];
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&qcount,NULL);
        if(qcount==0||qcount>128) continue;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&qcount,qp);
        for(uint32_t j=0;j<qcount;j++){
            if(!qp[j].queueCount||!(qp[j].queueFlags&VK_QUEUE_GRAPHICS_BIT)) continue;
            VkBool32 supported=VK_FALSE;
            TRY("queue_surface_support",vkGetPhysicalDeviceSurfaceSupportKHR(devices[i],j,surface,&supported));
            if(supported){
                physical=devices[i];queue_family=j;graphics_present=1;break;
            }
        }
    }
    NEED("graphics_present_queue",graphics_present);
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical,&props);
    api_version=props.apiVersion;
    NEED("physical_api_version",api_version>=VK_API_VERSION_1_1);
    ext_count=0;
    TRY("device_extension_count",vkEnumerateDeviceExtensionProperties(physical,NULL,&ext_count,NULL));
    NEED("device_extension_count",ext_count>0&&ext_count<=256);
    TRY("device_extensions",vkEnumerateDeviceExtensionProperties(physical,NULL,&ext_count,exts));
    device_extensions_observed=1;
    swapchain_ext=has_ext(exts,ext_count,device_exts[0]);
    device_maintenance=has_ext(exts,ext_count,device_exts[1]);
    NEED("device_maintenance_extension",swapchain_ext&&device_maintenance);
    VkPhysicalDeviceFeatures2 features={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&maintenance};
    vkGetPhysicalDeviceFeatures2(physical,&features);
    feature_observed=1;feature_supported=maintenance.swapchainMaintenance1==VK_TRUE;
    NEED("maintenance_feature",feature_supported);
    maintenance.swapchainMaintenance1=VK_TRUE;
    TRY("surface_capabilities",vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical,surface,&caps));
    NEED("surface_capabilities",caps.supportedUsageFlags&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    NEED("surface_transform",caps.currentTransform==VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
         &&(caps.supportedTransforms&VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR));
    NEED("surface_extent",caps.maxImageArrayLayers>=1);
    extent=caps.currentExtent;
    if(extent.width==UINT32_MAX&&extent.height==UINT32_MAX)
        extent=(VkExtent2D){(uint32_t)width,(uint32_t)height};
    NEED("surface_extent",extent.width==(uint32_t)width&&extent.height==(uint32_t)height
         &&extent.width>=caps.minImageExtent.width&&extent.width<=caps.maxImageExtent.width
         &&extent.height>=caps.minImageExtent.height&&extent.height<=caps.maxImageExtent.height);
    VkSurfaceFormatKHR formats[64];
    count=0;
    TRY("format_count",vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&count,NULL));
    NEED("format_count",count>0&&count<=64);
    TRY("formats",vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&count,formats));
    for(uint32_t i=0;i<count;i++){
        if(formats[i].colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR&&
           (formats[i].format==VK_FORMAT_R8G8B8A8_UNORM||formats[i].format==VK_FORMAT_B8G8R8A8_UNORM)){
            format=formats[i].format;color_space=formats[i].colorSpace;break;
        }
    }
    NEED("rgba_format",format!=VK_FORMAT_UNDEFINED);
    VkPresentModeKHR modes[32];
    count=0;
    TRY("present_mode_count",vkGetPhysicalDeviceSurfacePresentModesKHR(physical,surface,&count,NULL));
    NEED("present_mode_count",count>0&&count<=32);
    TRY("present_modes",vkGetPhysicalDeviceSurfacePresentModesKHR(physical,surface,&count,modes));
    for(uint32_t i=0;i<count;i++) if(modes[i]==VK_PRESENT_MODE_FIFO_KHR) fifo=1;
    NEED("fifo",fifo);
    if(caps.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) alpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    else if(caps.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) alpha=VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    NEED("composite_alpha",alpha!=0);
    NEED("image_count",caps.minImageCount>0&&caps.minImageCount<MAX_IMAGES);
    uint32_t requested=caps.minImageCount+1;
    if(caps.maxImageCount&&requested>caps.maxImageCount) requested=caps.maxImageCount;
    NEED("image_count",requested>=2&&requested<=MAX_IMAGES&&requested>=caps.minImageCount);
    float priority=1.0f;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=queue_family,
        .queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.pNext=&maintenance,.queueCreateInfoCount=1,
        .pQueueCreateInfos=&qi,.enabledExtensionCount=2,.ppEnabledExtensionNames=device_exts};
    TRY("device",vkCreateDevice(physical,&di,NULL,&device));
    feature_enabled=1;
    vkGetDeviceQueue(device,queue_family,0,&queue);
    VkSwapchainCreateInfoKHR sw={.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,.surface=surface,
        .minImageCount=requested,.imageFormat=format,.imageColorSpace=color_space,.imageExtent=extent,
        .imageArrayLayers=1,.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode=VK_SHARING_MODE_EXCLUSIVE,.preTransform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha=(VkCompositeAlphaFlagBitsKHR)alpha,.presentMode=VK_PRESENT_MODE_FIFO_KHR,.clipped=VK_TRUE};
    TRY("swapchain",vkCreateSwapchainKHR(device,&sw,NULL,&swapchain));
    TRY("swapchain_image_count",vkGetSwapchainImagesKHR(device,swapchain,&image_count,NULL));
    NEED("swapchain_image_count",image_count>=2&&image_count<=MAX_IMAGES);
    TRY("swapchain_images",vkGetSwapchainImagesKHR(device,swapchain,&image_count,images));
    VkAttachmentDescription attachment={.format=format,.samples=VK_SAMPLE_COUNT_1_BIT,
        .loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    VkAttachmentReference ref={.attachment=0,.layout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,
        .pColorAttachments=&ref};
    VkSubpassDependency dep={.srcSubpass=VK_SUBPASS_EXTERNAL,.dstSubpass=0,
        .srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT};
    VkRenderPassCreateInfo ri={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,.attachmentCount=1,
        .pAttachments=&attachment,.subpassCount=1,.pSubpasses=&sub,.dependencyCount=1,.pDependencies=&dep};
    TRY("render_pass",vkCreateRenderPass(device,&ri,NULL,&render_pass));
    for(uint32_t i=0;i<image_count;i++){
        VkImageViewCreateInfo vi={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=images[i],
            .viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
        TRY("image_view",vkCreateImageView(device,&vi,NULL,&views[i]));
        VkFramebufferCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,.renderPass=render_pass,
            .attachmentCount=1,.pAttachments=&views[i],.width=extent.width,.height=extent.height,.layers=1};
        TRY("framebuffer",vkCreateFramebuffer(device,&fi,NULL,&framebuffers[i]));
    }
    VkCommandPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=queue_family};
    TRY("command_pool",vkCreateCommandPool(device,&pi,NULL,&pool));
    VkCommandBufferAllocateInfo ci={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,
        .level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=FRAME_COUNT};
    TRY("commands",vkAllocateCommandBuffers(device,&ci,commands));
    for(unsigned i=0;i<FRAME_COUNT;i++){
        VkSemaphoreCreateInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        TRY("acquire_semaphore",vkCreateSemaphore(device,&si,NULL,&acquired[i]));
        TRY("render_semaphore",vkCreateSemaphore(device,&si,NULL,&rendered[i]));
        TRY("submit_fence",vkCreateFence(device,&fi,NULL,&fences[i]));
        TRY("present_fence",vkCreateFence(device,&fi,NULL,&present_fences[i]));
    }
    ready=1;stage="ready";result=VK_SUCCESS;
done:
    if(!ready) terminal=1;
    char out[1600];
    int n=snprintf(out,sizeof(out),
        "{\"stage\":\"%s\",\"vkResult\":%d,\"ready\":%s,\"nativeMachine\":62,\"pointerBytes\":%zu,"
        "\"nativeUidMatches\":%s,\"nativePidMatches\":%s,\"windowOwned\":%s,\"graphicsPresentQueue\":%s,"
        "\"windowWidth\":%d,\"windowHeight\":%d,\"extentWidth\":%u,\"extentHeight\":%u,"
        "\"apiVersion\":%u,\"format\":%d,\"colorSpace\":%d,\"fifo\":%s,\"compositeAlpha\":%d,\"imageCount\":%u,"
        "\"generation\":%d,\"loaderApiVersion\":%u,\"instanceExtensionsObserved\":%s,\"surfaceCapabilities2\":%s,"
        "\"surfaceMaintenanceExt\":%s,\"deviceExtensionsObserved\":%s,\"swapchainExt\":%s,\"swapchainMaintenanceExt\":%s,"
        "\"featureObserved\":%s,\"featureSupported\":%s,\"featureEnabled\":%s}",
        stage,(int)result,truth(ready),sizeof(void*),truth(uid_match),truth(pid_match),truth(window_owned),
        truth(graphics_present),window_width,window_height,extent.width,extent.height,api_version,
        (int)format,(int)color_space,truth(fifo),alpha,image_count,(int)generation,loader_version,
        truth(instance_extensions_observed),truth(caps2),truth(surface_maintenance),truth(device_extensions_observed),
        truth(swapchain_ext),truth(device_maintenance),truth(feature_observed),truth(feature_supported),truth(feature_enabled));
    if(n<0||(size_t)n>=sizeof(out)) return NULL;
    return (*env)->NewStringUTF(env,out);
#undef TRY
#undef NEED
}

JNIEXPORT jstring JNICALL
Java_org_blacklab_retireprobe_PresentProbe_presentNative(JNIEnv *env,jclass cls,jint ordinal) {
    (void)cls;
    const char *stage="frame_admission";
    VkResult result=VK_ERROR_INITIALIZATION_FAILED;
    int ar=NOT_CALLED,sr=NOT_CALLED,pr=NOT_CALLED,per=NOT_CALLED,fr=NOT_CALLED,pfr=NOT_CALLED;
    int index=-1, recorded=0,ok=0;
    uint32_t image=0;
    const float colors[2][4][4]={
        {{1,0,0,1},{0,1,0,1},{0,0,1,1},{1,1,0,1}},
        {{0,1,1,1},{1,0,1,1},{1,1,1,1},{0,0,0,1}}
    };
    if(!ready||terminal||frame_complete||ordinal!=active_generation||ordinal<1||ordinal>FRAME_COUNT) goto done;
    unsigned slot=(unsigned)(ordinal-1);
    stage="acquire";
    ar=(int)vkAcquireNextImageKHR(device,swapchain,NS_10S,acquired[slot],VK_NULL_HANDLE,&image);
    result=(VkResult)ar;
    if(result!=VK_SUCCESS) goto done; // no OUT_OF_DATE/SUBOPTIMAL recovery
    if(image>=image_count){stage="image_index";result=VK_ERROR_INITIALIZATION_FAILED;goto done;}
    index=(int)image;
    VkCommandBuffer cmd=commands[slot];
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    stage="begin_commands";result=vkBeginCommandBuffer(cmd,&begin);
    if(result!=VK_SUCCESS) goto done;
    VkClearValue clear={.color={{0,0,0,1}}};
    VkRenderPassBeginInfo rb={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=render_pass,
        .framebuffer=framebuffers[image],.renderArea={{0,0},extent},.clearValueCount=1,.pClearValues=&clear};
    vkCmdBeginRenderPass(cmd,&rb,VK_SUBPASS_CONTENTS_INLINE);
    for(unsigned q=0;q<4;q++){
        VkClearAttachment ca={.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT,.colorAttachment=0};
        for(unsigned k=0;k<4;k++) ca.clearValue.color.float32[k]=colors[slot][q][k];
        uint32_t x0=(q%2)*extent.width/2,x1=(q%2+1)*extent.width/2;
        uint32_t y0=(q/2)*extent.height/2,y1=(q/2+1)*extent.height/2;
        VkClearRect cr={.rect={{(int32_t)x0,(int32_t)y0},{x1-x0,y1-y0}},.baseArrayLayer=0,.layerCount=1};
        vkCmdClearAttachments(cmd,1,&ca,1,&cr);
    }
    vkCmdEndRenderPass(cmd);
    stage="end_commands";result=vkEndCommandBuffer(cmd);
    if(result!=VK_SUCCESS) goto done;
    recorded=1;
    VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=1,.pWaitSemaphores=&acquired[slot],
        .pWaitDstStageMask=&wait,.commandBufferCount=1,.pCommandBuffers=&cmd,
        .signalSemaphoreCount=1,.pSignalSemaphores=&rendered[slot]};
    stage="submit";sr=(int)vkQueueSubmit(queue,1,&submit,fences[slot]);result=(VkResult)sr;
    if(result!=VK_SUCCESS) goto done;
    VkResult one=(VkResult)NOT_CALLED;
    VkSwapchainPresentFenceInfoEXT pf={.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_EXT,
        .swapchainCount=1,.pFences=&present_fences[slot]};
    VkPresentInfoKHR present={.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.pNext=&pf,.waitSemaphoreCount=1,
        .pWaitSemaphores=&rendered[slot],.swapchainCount=1,.pSwapchains=&swapchain,.pImageIndices=&image,.pResults=&one};
    stage="present";pr=(int)vkQueuePresentKHR(queue,&present);per=(int)one;result=(VkResult)pr;
    if(result!=VK_SUCCESS) goto done;
    stage="per_swapchain_present";result=one;
    if(result!=VK_SUCCESS) goto done;
    stage="submit_fence";fr=(int)vkWaitForFences(device,1,&fences[slot],VK_TRUE,NS_20S);result=(VkResult)fr;
    if(result!=VK_SUCCESS) goto done;
    stage="present_fence";pfr=(int)vkWaitForFences(device,1,&present_fences[slot],VK_TRUE,NS_20S);result=(VkResult)pfr;
    if(result!=VK_SUCCESS) goto done;
    ok=1;frame_complete=1;stage="complete";
done:
    if(!ok) terminal=1;
    /* On any unresolved frame never enter the retirement function. */
    char out[640];
    int n=snprintf(out,sizeof(out),
        "{\"frame\":%d,\"stage\":\"%s\",\"vkResult\":%d,\"imageIndex\":%d,\"acquireResult\":%d,"
        "\"commandsRecorded\":%s,\"submitResult\":%d,\"presentResult\":%d,\"perSwapchainResult\":%d,"
        "\"submitFenceResult\":%d,\"presentFenceResult\":%d,\"presentPathComplete\":%s}",
        (int)ordinal,stage,(int)result,index,ar,truth(recorded),sr,pr,per,fr,pfr,truth(ok));
    if(n<0||(size_t)n>=sizeof(out)) return NULL;
    return (*env)->NewStringUTF(env,out);
}

/* Only one present per generation. Both explicit fences must have signaled.
 * No wait-idle inference, no use of old handles after destruction, and no cleanup
 * of partially submitted resources. Failure is terminal for the disposable AVD.
 */
JNIEXPORT jstring JNICALL
Java_org_blacklab_retireprobe_PresentProbe_retireNative(JNIEnv *env,jclass cls,jint generation) {
    (void)cls;
    const char *stage="retire_admission";
    int submit_status=NOT_CALLED,present_status=NOT_CALLED,destroyed=0,released=0;
    if(!ready||terminal||!frame_complete||generation!=active_generation
       ||generation<1||generation>2) goto done;
    unsigned slot=(unsigned)(generation-1);
    stage="submit_status";
    submit_status=(int)vkGetFenceStatus(device,fences[slot]);
    if(submit_status!=VK_SUCCESS) goto done;
    stage="present_status";
    present_status=(int)vkGetFenceStatus(device,present_fences[slot]);
    if(present_status!=VK_SUCCESS) goto done;

    vkDestroyCommandPool(device,pool,NULL);
    for(uint32_t i=0;i<image_count;i++){
        vkDestroyFramebuffer(device,framebuffers[i],NULL);
        vkDestroyImageView(device,views[i],NULL);
    }
    vkDestroyRenderPass(device,render_pass,NULL);
    for(unsigned i=0;i<FRAME_COUNT;i++){
        vkDestroySemaphore(device,acquired[i],NULL);
        vkDestroySemaphore(device,rendered[i],NULL);
        vkDestroyFence(device,fences[i],NULL);
        vkDestroyFence(device,present_fences[i],NULL);
    }
    vkDestroySwapchainKHR(device,swapchain,NULL);
    vkDestroyDevice(device,NULL);
    vkDestroySurfaceKHR(instance,surface,NULL);
    ANativeWindow_release(window);
    released=1;
    vkDestroyInstance(instance,NULL);
    destroyed=1;

    window=NULL;instance=VK_NULL_HANDLE;surface=VK_NULL_HANDLE;physical=VK_NULL_HANDLE;
    device=VK_NULL_HANDLE;queue=VK_NULL_HANDLE;swapchain=VK_NULL_HANDLE;render_pass=VK_NULL_HANDLE;
    pool=VK_NULL_HANDLE;extent=(VkExtent2D){0,0};format=VK_FORMAT_UNDEFINED;
    image_count=0;queue_family=0;api_version=0;
    memset(images,0,sizeof(images));memset(views,0,sizeof(views));
    memset(framebuffers,0,sizeof(framebuffers));memset(acquired,0,sizeof(acquired));
    memset(rendered,0,sizeof(rendered));memset(fences,0,sizeof(fences));
    memset(present_fences,0,sizeof(present_fences));memset(commands,0,sizeof(commands));
    ready=0;frame_complete=0;active_generation=0;retired_generation=generation;
    stage="retired";
done:
    if(!destroyed||generation==2) terminal=1;
    char out[400];
    int n=snprintf(out,sizeof(out),
        "{\"generation\":%d,\"stage\":\"%s\",\"submitFenceStatus\":%d,\"presentFenceStatus\":%d,"
        "\"destroyCallsReturned\":%s,\"windowReferenceReleased\":%s,\"retired\":%s}",
        (int)generation,stage,submit_status,present_status,truth(destroyed),truth(released),truth(destroyed&&released));
    if(n<0||(size_t)n>=sizeof(out)) return NULL;
    return (*env)->NewStringUTF(env,out);
}
