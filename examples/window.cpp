#include <tpl/platform.hpp>
#include <iostream>
#include <thread>
int main(){tpl::Platform p;if(auto s=p.init();!s){std::cerr<<tpl::error_name(s.code)<<'\n';return 1;}auto w=p.create();if(!w){auto s=p.shutdown();(void)s;return 1;}while(true){if(!p.begin_frame()||!p.poll())break;auto s=p.state(*w);if(!s||s->close_requested)break;std::this_thread::sleep_for(std::chrono::milliseconds(1));}return p.shutdown()?0:1;}
