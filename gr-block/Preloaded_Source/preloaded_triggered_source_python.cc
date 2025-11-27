/* -*- c++ -*- */
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <gnuradio/battack/preloaded_triggered_source.h>

namespace py = pybind11;

void bind_preloaded_triggered_source(py::module& m)
{
    using preloaded_triggered_source = ::gr::battack::preloaded_triggered_source;

    py::class_<preloaded_triggered_source, gr::sync_block, gr::block, gr::basic_block,
        std::shared_ptr<preloaded_triggered_source>>(m, "preloaded_triggered_source", "Preloaded Triggered Source Block")

        .def(py::init(&preloaded_triggered_source::make),
           py::arg("itemsize"),
           py::arg("filename"),
           py::arg("repeat") = false,
           py::arg("use_trigger") = true,
           py::arg("threshold") = 0.5,
           "Create a preloaded triggered source"
        )

        .def("load_file", &preloaded_triggered_source::load_file,
           py::arg("filename"),
           "Load a new file into memory"
        );
}

