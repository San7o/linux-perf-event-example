// SPDX-License-Identifier: GPL-2.0-only
// Author:  Giovanni Santini
// Mail:    giovanni.santini@proton.me
// Github:  @San7o

#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/perf_event.h>
#include <linux/uaccess.h>

/* Performance Monitor Unit */
static struct pmu hello_pmu;

static struct task_struct *hello_perf_tsk;
static atomic64_t global_counter = ATOMIC64_INIT(0);

/* Here out PMU handles only a single event, and does not distinguish
   amount events. If we were to provide multiple events, we would need
   to check the event->attr.config variable which specifies the event
   number */

static int hello_pmu_init(struct perf_event *event)
{    
  if (event->attr.type != hello_pmu.type)
    return -ENOENT;

  if (is_sampling_event(event))
    return -EINVAL;

  event->hw.state = PERF_HES_STOPPED | PERF_HES_UPTODATE;

  return 0;
}

static void hello_pmu_read(struct perf_event *event)
{
  local64_set(&event->count, atomic64_read(&global_counter));
}

static void hello_pmu_start(struct perf_event *event, int flags)
{
  event->hw.state &= ~(PERF_HES_STOPPED | PERF_HES_UPTODATE);
}

static int hello_pmu_add(struct perf_event *event, int flags)
{
  u64 now = atomic64_read(&global_counter);
  
  local64_set(&event->count, 0);
  local64_set(&event->hw.prev_count, now);

  if (flags & PERF_EF_START)
    hello_pmu_start(event, flags);
  
  return 0;
}

static void hello_pmu_stop(struct perf_event *event, int flags)
{
  hello_pmu_read(event);
  event->hw.state |= PERF_HES_STOPPED;
}

static void hello_pmu_del(struct perf_event *event, int flags)
{
  hello_pmu_stop(event, flags);
}

static void hello_pmu_enable(struct pmu *pmu) { }

static void hello_pmu_disable(struct pmu *pmu) { }

static void hello_perf_increment(void)
{
  atomic64_inc(&global_counter);
}

static void hello_perf_thread_func(void)
{
  set_current_state(TASK_INTERRUPTIBLE);
  schedule_timeout(HZ);

  printk("Hello perf!\n");
  hello_perf_increment();
}


static int hello_perf_thread(void *arg)
{
  while (!kthread_should_stop())
    hello_perf_thread_func();

  return 0;
}

static int __init hello_perf_init(void)
{
  int ret;

  memset(&hello_pmu, 0, sizeof(hello_pmu));

  hello_pmu.task_ctx_nr  = perf_invalid_context;  /* global context */
  hello_pmu.capabilities = PERF_PMU_CAP_NO_INTERRUPT; /* we do not generate interrupt */
  hello_pmu.event_init   = hello_pmu_init;
  hello_pmu.add          = hello_pmu_add;
  hello_pmu.del          = hello_pmu_del;
  hello_pmu.start        = hello_pmu_start;
  hello_pmu.stop         = hello_pmu_stop;
  hello_pmu.read         = hello_pmu_read;
  hello_pmu.pmu_enable   = hello_pmu_enable;
  hello_pmu.pmu_disable  = hello_pmu_disable;
  
  ret = perf_pmu_register(&hello_pmu, "hello_pmu", -1);
  if (ret)
    return ret;
    
  pr_info("hello_pmu registered with type %d\n", hello_pmu.type);
  
  hello_perf_tsk = kthread_run(hello_perf_thread, NULL, "hello-perf-thread");
  if (IS_ERR(hello_perf_tsk))
    return -1;

  return 0;
}

static void __exit hello_perf_cleanup(void)
{
  if (hello_perf_tsk)
    kthread_stop(hello_perf_tsk);

  perf_pmu_unregister(&hello_pmu);
}

module_init(hello_perf_init);
module_exit(hello_perf_cleanup);

MODULE_AUTHOR("Giovanni Santini");
MODULE_DESCRIPTION("tracepoints example");
MODULE_LICENSE("GPL v2");
