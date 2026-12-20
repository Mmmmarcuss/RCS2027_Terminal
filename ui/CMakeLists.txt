# 文件功用：暴露UI模块目录，不引入真实业务依赖。
# 开发说明：QML资源由app目标打包；页面只消费view_models和类型化操作接口。
add_library(terminal_ui INTERFACE)
target_link_libraries(terminal_ui INTERFACE terminal::contracts)
