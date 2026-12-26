#pragma once

namespace routeready {

template <class... Functions> struct Overloaded : Functions... {
    using Functions::operator()...;
};

}  // namespace routeready
