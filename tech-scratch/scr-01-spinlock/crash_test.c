// crash_test.c
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/slab.h>       // 内存分配
#include <linux/delay.h>      // 延时
#include <linux/spinlock.h>   // 自旋锁
#include <linux/kthread.h>    // 内核线程
#include <linux/string.h>

// 模块参数：通过 insmod crash_test.ko crash_mode=X 来选择场景
static int crash_mode = 0;
module_param(crash_mode, int, 0644);
MODULE_PARM_DESC(crash_mode, "0:None, 1:UAF, 2:SoftLockup, 3:SleepInAtomic, 4:OOB");

// 模拟真实 OEM 驱动中的硬件上下文结构体
struct oem_sensor_ctx {
    int *dma_buffer;
    spinlock_t hw_lock;
    bool is_active;
    char sensor_name[32];
};

static struct oem_sensor_ctx *g_ctx = NULL;

/* * 场景 1：Use-After-Free (UAF) 释放后使用
 * 真实场景：异步任务（如工作队列或中断）访问了已经被 unload 或者 close 释放的缓冲区。
 */
static void trigger_uaf(void)
{
    pr_info("[JAI_TEST] Triggering Use-After-Free...\n");
    g_ctx->dma_buffer = kmalloc(1024, GFP_KERNEL);
    if (!g_ctx->dma_buffer) return;
    
    // 模拟驱动正常释放了内存
    kfree(g_ctx->dma_buffer);
    
    // 致命错误：没有将指针置空，后续的硬件中断或回调仍试图向里面写数据
    g_ctx->dma_buffer[0] = 0xDEADBEEF; // 这里会触发 KASAN 报警或直接 Oops
}

/* * 场景 2：Soft Lockup (看门狗超时)
 * 真实场景：驱动死等一个损坏的硬件寄存器状态（比如 I2C 没 ACK），且没有设置超时机制。
 */
static void trigger_soft_lockup(void)
{
    pr_info("[JAI_TEST] Triggering Soft Lockup (Watchdog timeout)...\n");
    
    // 关闭抢占并获取自旋锁，模拟中断上下文或临界区
    spin_lock(&g_ctx->hw_lock);
    
    // 模拟死等硬件寄存器 Ready 位
    pr_info("[JAI_TEST] Waiting for hardware ready bit endlessly...\n");
    while (1) {
        // 无限循环，CPU 无法调度其他任务，RCU 会卡死，最终触发 Watchdog reset
        cpu_relax(); 
    }
    
    spin_unlock(&g_ctx->hw_lock);
}

/* * 场景 3：Sleeping while atomic (原子上下文中休眠)
 * 真实场景：在自旋锁或中断上下文中，调用了可能引起休眠的函数（如 msleep, mutex_lock, copy_from_user, 或者 GFP_KERNEL 的 kmalloc）。
 */
static void trigger_sleep_in_atomic(void)
{
    void *tmp_buf;
    pr_info("[JAI_TEST] Triggering Sleep in Atomic Context...\n");
    
    spin_lock(&g_ctx->hw_lock);
    
    // 致命错误：自旋锁内不允许休眠！GFP_KERNEL 可能会为了回收内存而休眠。
    // 应该使用 GFP_ATOMIC。
    // 但应该不会报错，因为目前内存充足不会回收而错误
    pr_info("[JAI_TEST] Allocating memory with GFP_KERNEL inside spinlock...\n");
    tmp_buf = kmalloc(4096, GFP_KERNEL); 
    
    // 所以直接调用休眠导致报错易观察
    msleep(100); 
    
    if (tmp_buf) kfree(tmp_buf);
    spin_unlock(&g_ctx->hw_lock);
}

/* * 场景 4：Out-Of-Bounds (OOB) 越界访问
 * 真实场景：盲目相信用户态 IOCTL 传进来的 size 参数，导致 memcpy 覆盖了相邻的内核结构体。
 */
static void trigger_out_of_bounds(void)
{
    char *kbuf;
    int fake_user_size = 64; // 假设用户态恶意传入了一个大于缓冲区的 size
    
    pr_info("[JAI_TEST] Triggering Out-Of-Bounds write...\n");
    
    kbuf = kmalloc(32, GFP_KERNEL); // 内核只分配了 32 字节
    if (!kbuf) return;
    
    // 致命错误：没有校验 fake_user_size <= 32，直接写爆了 SLAB/SLUB 内存池
    memset(kbuf, 0xAA, fake_user_size); 
    
    kfree(kbuf);
}

static int __init own_init(void)
{
    pr_info("[JAI_TEST] Module loading, crash_mode = %d\n", crash_mode);
    
    // 初始化伪造的硬件上下文
    g_ctx = kzalloc(sizeof(*g_ctx), GFP_KERNEL);
    if (!g_ctx) {
        pr_err("[JAI_TEST] Failed to allocate context\n");
        return -ENOMEM;
    }
    spin_lock_init(&g_ctx->hw_lock);
    strcpy(g_ctx->sensor_name, "IMX989_CAMERA");
    
    // 根据参数路由到对应的故障场景
    switch (crash_mode) {
        case 1: trigger_uaf(); break;
        case 2: trigger_soft_lockup(); break;
        case 3: trigger_sleep_in_atomic(); break;
        case 4: trigger_out_of_bounds(); break;
        default:
            pr_info("[JAI_TEST] Safe mode loaded. Use crash_mode=[1-4] to trigger crash.\n");
            break;
    }

    return 0;
}

static void __exit own_exit(void)
{
    if (g_ctx) {
        kfree(g_ctx);
        g_ctx = NULL;
    }
    pr_info("[JAI_TEST] Module unloaded.\n");
}

module_init(own_init);
module_exit(own_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("leo.luo");
MODULE_DESCRIPTION("Enterprise level crash-test kernel module");
MODULE_VERSION("2.0");
