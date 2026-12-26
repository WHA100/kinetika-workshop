#pragma once
#include "base.hpp"
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <mach/mach.h>
#endif
namespace KinetikaCore {
using Clock=chrono::steady_clock;
double elapsed(Clock::time_point t){return chrono::duration<double,milli>(Clock::now()-t).count();}
double rss(){
#ifdef _WIN32
 PROCESS_MEMORY_COUNTERS info{};
 if(!GetProcessMemoryInfo(GetCurrentProcess(),&info,sizeof(info)))return -1;
 return info.WorkingSetSize/1048576.;
#else
 mach_task_basic_info_data_t info{};
 mach_msg_type_number_t n=MACH_TASK_BASIC_INFO_COUNT;
 if(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,(task_info_t)&info,&n)!=KERN_SUCCESS)return -1;
 return info.resident_size/1048576.;
#endif
}
}
