#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>

MODULE_LICENSE("GPL");

#define NUM_JOBS   3
#define MAX_ACTIVE 2

struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
};

static struct workqueue_struct *tsulab_wq;
static struct lab_work *jobs[NUM_JOBS];

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item = container_of(work, struct lab_work, work);
    unsigned int stage;

    for (stage = 0; stage < item->stages; ++stage) {
        pr_info("tsulab: work %u: stage %u/%u\n",
                item->id, stage + 1, item->stages);

        msleep(1000);
        item->completed = stage + 1;
    }

    pr_info("tsulab: work %u finished\n", item->id);
}

static int __init tsulab_init(void)
{
    int i;

    tsulab_wq = alloc_workqueue("tsulab_queue", WQ_UNBOUND, MAX_ACTIVE);
    if (!tsulab_wq)
        return -ENOMEM;

    for (i = 0; i < NUM_JOBS; ++i) {
        jobs[i] = kmalloc(sizeof(*jobs[i]), GFP_KERNEL);
        if (!jobs[i]) {
            while (--i >= 0)
                kfree(jobs[i]);

            destroy_workqueue(tsulab_wq);
            return -ENOMEM;
        }
    }

    for (i = 0; i < NUM_JOBS; ++i) {
        jobs[i]->id = i + 1;
        jobs[i]->stages = 3 + (get_random_u32() % 3);
        jobs[i]->completed = 0;

        INIT_WORK(&jobs[i]->work, lab_work_handler);
        queue_work(tsulab_wq, &jobs[i]->work);
    }

    pr_info("tsulab: %d works queued, init finished immediately\n",
            NUM_JOBS);

    return 0;
}

static void __exit tsulab_exit(void)
{
    int i;

    pr_info("tsulab: waiting for works to finish\n");

    flush_workqueue(tsulab_wq);

    for (i = 0; i < NUM_JOBS; ++i) {
        pr_info("tsulab: work %u completed %u/%u stages\n",
                jobs[i]->id, jobs[i]->completed, jobs[i]->stages);
        kfree(jobs[i]);
    }

    destroy_workqueue(tsulab_wq);

    pr_info("tsulab: all works completed, queue destroyed\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
