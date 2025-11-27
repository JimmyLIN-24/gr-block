/* -*- c++ -*- */
#include "preloaded_triggered_source_impl.h"
#include <gnuradio/io_signature.h>
#include <gnuradio/thread/thread.h>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <cstring> // for memcpy
#include <boost/bind/bind.hpp>

namespace gr {
namespace battack {

    preloaded_triggered_source::sptr preloaded_triggered_source::make(size_t itemsize,
                                                                      const char* filename,
                                                                      bool repeat,
                                                                      bool use_trigger,
                                                                      float threshold)
    {
        return gnuradio::make_block_sptr<preloaded_triggered_source_impl>(
            itemsize, filename, repeat, use_trigger, threshold);
    }

    preloaded_triggered_source_impl::preloaded_triggered_source_impl(size_t itemsize,
                                                                     const char* filename,
                                                                     bool repeat,
                                                                     bool use_trigger,
                                                                     float threshold)
        : sync_block("preloaded_triggered_source",
                     io_signature::make(1, 1, sizeof(float)),
                     io_signature::make(1, 1, itemsize)),
          d_itemsize(itemsize),
          d_repeat(repeat),
          d_use_trigger(use_trigger),
          d_threshold(threshold),
          d_buffer_size_items(0),
          d_read_index(0),
          d_playing(false),
          d_has_triggered(false),
          d_last_trigger_val(0.0f)
    {
        message_port_register_in(pmt::mp("trigger_msg"));
        set_msg_handler(pmt::mp("trigger_msg"),
            boost::bind(&preloaded_triggered_source_impl::handle_trigger_msg, this, boost::placeholders::_1));

        load_file(filename);
        
        if (!d_use_trigger) {
            d_has_triggered = true;
            d_playing = true;
        }
    }

    preloaded_triggered_source_impl::~preloaded_triggered_source_impl()
    {
    }

    void preloaded_triggered_source_impl::load_file(const char* filename)
    {
        gr::thread::scoped_lock lock(d_mutex);
        
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file) {
            throw std::runtime_error("Cannot open file for preloading");
        }
        
        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);
        
        if (size % d_itemsize != 0) {
            // Warn or handle misalignment
        }
        
        d_buffer_size_items = size / d_itemsize;
        d_buffer.resize(size);
        
        if (!file.read(d_buffer.data(), size)) {
            throw std::runtime_error("Reading file failed");
        }
        
        d_read_index = 0;
    }

    void preloaded_triggered_source_impl::handle_trigger_msg(pmt::pmt_t msg)
    {
        gr::thread::scoped_lock lock(d_mutex);
        if (d_use_trigger && !d_has_triggered) {
            d_has_triggered = true;
            d_playing = true;
            d_read_index = 0;
        }
    }

    int preloaded_triggered_source_impl::work(int noutput_items,
                                              gr_vector_const_void_star& input_items,
                                              gr_vector_void_star& output_items)
    {
        const float* in_trigger = (const float*)input_items[0];
        char* out_data = (char*)output_items[0];

        gr::thread::scoped_lock lock(d_mutex);

        if (d_buffer_size_items == 0) {
             memset(out_data, 0, noutput_items * d_itemsize);
             return noutput_items;
        }

        int i = 0;
        while (i < noutput_items) {
            // Phase 1: Check Trigger
            if (d_use_trigger && !d_has_triggered) {
                bool triggered_now = false;
                for (; i < noutput_items; i++) {
                    float current_val = in_trigger[i];
                    if ((current_val > d_threshold) && (d_last_trigger_val <= d_threshold)) {
                        triggered_now = true;
                        d_has_triggered = true;
                        d_playing = true;
                        d_read_index = 0;
                        d_last_trigger_val = current_val;
                        break; 
                    }
                    d_last_trigger_val = current_val;
                    memset(out_data, 0, d_itemsize);
                    out_data += d_itemsize;
                }
                if (!triggered_now) return noutput_items;
            }

            // Phase 2: Playback (Fast Memcpy)
            if (d_playing) {
                int items_needed = noutput_items - i;
                size_t items_available = d_buffer_size_items - d_read_index;
                int items_to_copy = std::min((int)items_available, items_needed);
                
                if (items_to_copy > 0) {
                    memcpy(out_data, &d_buffer[d_read_index * d_itemsize], items_to_copy * d_itemsize);
                    out_data += items_to_copy * d_itemsize;
                    d_read_index += items_to_copy;
                    i += items_to_copy;
                    items_needed -= items_to_copy;
                }
                
                if (d_read_index >= d_buffer_size_items) {
                    if (d_repeat) {
                        d_read_index = 0;
                    } else {
                        d_playing = false;
                        if (items_needed > 0) {
                            memset(out_data, 0, items_needed * d_itemsize);
                            out_data += items_needed * d_itemsize;
                            i += items_needed;
                        }
                        return noutput_items;
                    }
                }
            } else {
                int items_left = noutput_items - i;
                memset(out_data, 0, items_left * d_itemsize);
                return noutput_items;
            }
        }

        return noutput_items;
    }

} // namespace battack
} // namespace gr

