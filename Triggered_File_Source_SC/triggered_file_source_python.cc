/***************************************************************************
 *
 * 手动编写的 Python Binding
 * 对应 C++ 类: gr::battack::triggered_file_source
 *
 ***************************************************************************/
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <gnuradio/battack/triggered_file_source.h>

namespace py = pybind11;

void bind_triggered_file_source(py::module& m)
{
    using triggered_file_source = ::gr::battack::triggered_file_source;

    py::class_<triggered_file_source, gr::sync_block, gr::block, gr::basic_block,
        std::shared_ptr<triggered_file_source>>(m, "triggered_file_source", "Triggered File Source Block")

        .def(py::init(&triggered_file_source::make),
           py::arg("itemsize"),
           py::arg("filename"),
           py::arg("repeat") = false,
           py::arg("use_trigger") = true,
           py::arg("threshold") = 0.5,
           py::arg("offset") = 0,
           py::arg("len") = 0,
           "Create a triggered file source"
        )

        .def("open", &triggered_file_source::open,
           py::arg("filename"),
           py::arg("offset") = 0,
           py::arg("len") = 0,
           "Open a new file"
        )
        
        .def("close", &triggered_file_source::close,
           "Close the file"
        );
}
