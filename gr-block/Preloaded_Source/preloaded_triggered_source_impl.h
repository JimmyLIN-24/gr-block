/* -*- c++ -*- */
#ifndef INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_IMPL_H
#define INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_IMPL_H

#include "preloaded_triggered_source.h"
#include <boost/thread/mutex.hpp>
#include <vector>
#include <stdio.h>

namespace gr {
namespace battack {

    class preloaded_triggered_source_impl : public preloaded_triggered_source
    {
    private:
        const size_t d_itemsize;
        bool d_repeat;
        bool d_use_trigger;
        float d_threshold;
        
        std::vector<char> d_buffer;
        size_t d_buffer_size_items;
        size_t d_read_index;
        
        bool d_playing;
        bool d_has_triggered;
        float d_last_trigger_val;
        
        boost::mutex d_mutex;

        void handle_trigger_msg(pmt::pmt_t msg);

    public:
        preloaded_triggered_source_impl(size_t itemsize,
                                        const char* filename,
                                        bool repeat,
                                        bool use_trigger,
                                        float threshold);
        ~preloaded_triggered_source_impl() override;

        void load_file(const char* filename) override;

        int work(int noutput_items,
                 gr_vector_const_void_star& input_items,
                 gr_vector_void_star& output_items) override;
    };

} // namespace battack
} // namespace gr

#endif /* INCLUDED_BATTACK_PRELOADED_TRIGGERED_SOURCE_IMPL_H */

