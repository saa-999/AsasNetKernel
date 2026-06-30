#include "Memory/Model/Fast/conn_pool.h"
#include <unistd.h>

 static size_t get_os_page_size(){
	#if defined(_WIN32) || defined (_WIN64)
       SYSTEM_INFO sysInfo;
       GetSystemInfo(&sysInfo);
       return (size_t)sysInfo.dwPageSize;
       #else
       long sizePage = sysconf(_SC_PAGESIZE);
       if(sizePage == -1) return(size_t)4096;
       return (size_t)sizePage;
       #endif
       return (size_t)4096;
}
