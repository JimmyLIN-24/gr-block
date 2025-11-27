/* -*- c++ -*- */
#ifndef INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_IMPL_H
#define INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_IMPL_H

#include <gnuradio/battack/triggered_file_source.h>
#include <boost/thread/mutex.hpp>
#include <stdio.h>

namespace gr {
namespace battack {

    class triggered_file_source_impl : public triggered_file_source
    {
    private:
        const size_t d_itemsize;
        bool d_repeat;              // 是否循环
        bool d_use_trigger;         // 是否使用触发
        float d_threshold;
        uint64_t d_start_offset_items;
        uint64_t d_length_items;
        uint64_t d_items_remaining;
        
        FILE* d_fp;
        FILE* d_new_fp;
        
        bool d_playing;             // 当前是否正在播放
        bool d_has_triggered;       // 是否已经触发过
        bool d_updated;
        bool d_seekable;
        
        float d_last_trigger_val;   // 记录上一个触发信号的值，用于检测上升沿
        
        boost::mutex fp_mutex;

        void do_update();
        
        // 辅助函数声明
        int read_chunk(char* out_buffer, int max_items);
        
        // 消息处理回调
        void handle_trigger_msg(pmt::pmt_t msg);

    public:
        triggered_file_source_impl(size_t itemsize,
                                   const char* filename,
                                   bool repeat,
                                   bool use_trigger,
                                   float threshold,
                                   uint64_t offset,
                                   uint64_t len);
        ~triggered_file_source_impl() override;

        void open(const char* filename, uint64_t offset, uint64_t len) override;
        void close() override;

        int work(int noutput_items,
                 gr_vector_const_void_star& input_items,
                 gr_vector_void_star& output_items) override;
    };

} // namespace battack
} // namespace gr

#endif /* INCLUDED_BATTACK_TRIGGERED_FILE_SOURCE_IMPL_H */
