/* -*- c++ -*- */
#ifndef INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_H
#define INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_H

#include <gnuradio/blocks/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace battack {

    /*!
     * \brief 带触发功能的File Source
     * \ingroup battack
     *
     * 模式说明：
     * 1. use_trigger = false: 忽略触发端口，模块启动即播放。
     * 2. use_trigger = true: 模块启动后输出0，等待触发信号。
     * 
     * 触发行为：
     * 仅响应第一次触发。触发后开始播放。
     * 
     * 循环行为：
     * repeat = true: 播放结束后自动从头循环。
     * repeat = false: 播放结束后停止输出（输出0），且不再响应触发。
     */
    class BLOCKS_API triggered_file_source : virtual public gr::sync_block
    {
    public:
        typedef std::shared_ptr<triggered_file_source> sptr;

        static sptr make(size_t itemsize,
                         const char* filename,
                         bool repeat = false,
                         bool use_trigger = true,
                         float threshold = 0.5,
                         uint64_t offset = 0,
                         uint64_t len = 0);

        virtual void open(const char* filename, uint64_t offset = 0, uint64_t len = 0) = 0;
        virtual void close() = 0;
    };

} // namespace battack
} // namespace gr

#endif /* INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_H */
