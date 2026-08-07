#ifndef PROJECT_STATUS_H
#define PROJECT_STATUS_H

typedef enum
{
    kProjectStatus_Ok = 0,
    kProjectStatus_InvalidArgument,
    kProjectStatus_NotInitialized,
    kProjectStatus_Busy,
    kProjectStatus_NoData,
    kProjectStatus_HardwareError
} project_status_t;

#endif /* PROJECT_STATUS_H */
