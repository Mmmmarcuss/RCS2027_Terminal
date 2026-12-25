# 文件功用：建立QML展示模型与视频呈现适配的独立构建目标。
# 开发说明：公共头文件只传递实际依赖，预留入口不代表业务已完成。
add_library(terminal_view_models STATIC
    src/MatchViewModel.cpp
    src/RobotViewModel.cpp
    src/MapViewModel.cpp
    src/MapCoordinateTransform.cpp
    src/HeavyRobotViewModel.cpp
    src/CommandViewModel.cpp
    src/LinkStatusViewModel.cpp
    src/VideoPresenter.cpp
)
target_link_libraries(terminal_view_models PUBLIC terminal::contracts)
target_include_directories(terminal_view_models PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_sources(terminal_view_models PRIVATE
    include/terminal/view_models/MapViewModel.h
    include/terminal/view_models/MapCoordinateTransform.h
    include/terminal/view_models/MatchViewModel.h
    include/terminal/view_models/VideoPresenter.h
    include/terminal/view_models/RobotViewModel.h
    include/terminal/view_models/LinkStatusViewModel.h
)
set_target_properties(terminal_view_models PROPERTIES AUTOMOC ON)
target_link_libraries(terminal_view_models PUBLIC Qt6::Core)
