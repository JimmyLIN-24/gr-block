/* -*- c++ -*- */
#ifndef INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_H
#define INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_H

#include <gnuradio/blocks/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace battack {

    /*!
     * \brief 预加载到内存的高性能触发式源
     * \ingroup battack
     *
     * 将整个文件预先读入内存，运行时直接进行内存拷贝。
     * 性能远高于普通 File Source，适合高采样率（100M+）场景。
     */
    class BLOCKS_API preloaded_triggered_source : virtual public gr::sync_block
    {
    public:
        typedef std::shared_ptr<preloaded_triggered_source> sptr;

        static sptr make(size_t itemsize,
                         const char* filename,
                         bool repeat = false,
                         bool use_trigger = true,
                         float threshold = 0.5);
                         
        virtual void load_file(const char* filename) = 0;
    };

} // namespace battack
} // namespace gr

#endif /* INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_H */

