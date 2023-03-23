/*
#######################################################
#        Copyright (c) 2023 Marvell Technology        #
#######################################################
#######################################################
#                Marvell Confidential                 #
#######################################################
*/


#include "iphi_canopus_defines.h"
#include "iphi_canopus_api.h"

namespace ec {
namespace dsp {
namespace canopus {

void IPHI_Echo (IPHI_Echo_arg_t *arg)
{
	arg->header.Length = 512;
	arg->header.Command = 0x1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 508;
	arg->header.Reserved = 0;
}

void IPHI_ControlTask (IPHI_ControlTask_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_ExceptionBacktrace (IPHI_ExceptionBacktrace_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 136;
	arg->header.Reserved = 0;
}

void IPHI_Hlupgrade (IPHI_Hlupgrade_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_ReadRegister (IPHI_ReadRegister_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1E4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_WriteRegister (IPHI_WriteRegister_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1E3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_UpdateOneRegister (IPHI_UpdateOneRegister_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x1E2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_ReadFirmwareInformation (IPHI_ReadFirmwareInformation_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x1E1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 92;
	arg->header.Reserved = 0;
}

void IPHI_GetGpio (IPHI_GetGpio_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1DC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetGpio (IPHI_SetGpio_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1DB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetChipId (IPHI_GetChipId_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x1E5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetGpioMap (IPHI_SetGpioMap_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1DD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetGpioMap (IPHI_GetGpioMap_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1DE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetBerThresholdToGpio (IPHI_SetBerThresholdToGpio_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x29C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetAlarmsToGpio (IPHI_SetEthernetAlarmsToGpio_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x2B5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetAlarmsToGpio (IPHI_GetEthernetAlarmsToGpio_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2B6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetTransceiverMode (IPHI_SetTransceiverMode_arg_t *arg)
{
	arg->header.Length = 32;
	arg->header.Command = 0x100;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLoopbackMode (IPHI_SetLoopbackMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x105;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLoopbackMode (IPHI_GetLoopbackMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x106;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostBallMap (IPHI_SetHostBallMap_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x103;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetHostDynamicReprovisioning (IPHI_SetHostDynamicReprovisioning_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x102;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetTransceiverMode (IPHI_GetTransceiverMode_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x101;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_GetHostBallMap (IPHI_GetHostBallMap_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x104;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOpticalMonitorTriggerSource (IPHI_SetOpticalMonitorTriggerSource_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x20A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetPerformanceMonitorTriggerSource (IPHI_SetPerformanceMonitorTriggerSource_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x16A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOpticalMonitorTriggerSource (IPHI_GetOpticalMonitorTriggerSource_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x20B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetPerformanceMonitorTriggerSource (IPHI_GetPerformanceMonitorTriggerSource_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x16B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_TriggerMonitors (IPHI_TriggerMonitors_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x16C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetPcsMode (IPHI_SetPcsMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x107;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsMode (IPHI_GetPcsMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x108;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetCfecFrameSize (IPHI_GetCfecFrameSize_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0xFB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_ReStartLineIngressDsp (IPHI_ReStartLineIngressDsp_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1F5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_ResetTransceiver (IPHI_ResetTransceiver_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1F4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetClientSwap (IPHI_SetClientSwap_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x153;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetClientSwap (IPHI_GetClientSwap_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x154;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetFec (IPHI_SetEthernetFec_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x196;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetFec (IPHI_GetEthernetFec_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x197;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig (IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 24;
	arg->header.Command = 0x149;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig (IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x14A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnHardwareAlarmsInterfacesConfig (IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x145;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnHardwareAlarmsInterfacesConfig (IPHI_GetOtnHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x146;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig (IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x147;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig (IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x148;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetHardwareAlarmsInterfacesConfig (IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x14B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetHardwareAlarmsInterfacesConfig (IPHI_GetEthernetHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x14C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOHardwareAlarmsInterfacesConfig (IPHI_GetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x14E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexOHardwareAlarmsInterfacesConfig (IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x14D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexEHardwareAlarmsInterfacesConfig (IPHI_GetFlexEHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x150;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexEHardwareAlarmsInterfacesConfig (IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x14F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetGmpConsequentActionConfig (IPHI_SetGmpConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1F9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetGmpConsequentActionConfig (IPHI_GetGmpConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1FA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetConsequentActionsConfig (IPHI_SetEthernetConsequentActionsConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x155;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetConsequentActionsConfig (IPHI_GetEthernetConsequentActionsConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x156;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexOConsequentActionsConfig (IPHI_SetFlexOConsequentActionsConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x157;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOConsequentActionsConfig (IPHI_GetFlexOConsequentActionsConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x158;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEnableConsequentActions (IPHI_SetEnableConsequentActions_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x15B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEnableConsequentActions (IPHI_GetEnableConsequentActions_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x15C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetMaintenanceSignalConfig (IPHI_SetEthernetMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x15D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetMaintenanceSignalConfig (IPHI_GetEthernetMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x15E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpPmCounters (IPHI_GetOtnOhpPmCounters_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x168;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexoGroupConfig (IPHI_SetFlexoGroupConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x151;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexoGroupConfig (IPHI_GetFlexoGroupConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x152;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtlcGroupConfig (IPHI_SetOtlcGroupConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2D8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtlcGroupConfig (IPHI_GetOtlcGroupConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2D9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOOhpSinkFieldsAccepted (IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x213;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 44;
	arg->header.Reserved = 0;
}

void IPHI_SetPcsFramePauseConfig (IPHI_SetPcsFramePauseConfig_arg_t *arg)
{
	arg->header.Length = 32;
	arg->header.Command = 0x215;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsFramePauseConfig (IPHI_GetPcsFramePauseConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x216;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 28;
	arg->header.Reserved = 0;
}

void IPHI_SetPcsMlgAlignmentMarkers (IPHI_SetPcsMlgAlignmentMarkers_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x225;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsMlgAlignmentMarkers (IPHI_GetPcsMlgAlignmentMarkers_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x226;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetIdleTrafficTimer (IPHI_SetEthernetIdleTrafficTimer_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x22E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetIdleTrafficTimer (IPHI_GetEthernetIdleTrafficTimer_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x22F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetIdleTrafficTimerDirection (IPHI_SetEthernetIdleTrafficTimerDirection_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetIdleTrafficTimerDirection (IPHI_GetEthernetIdleTrafficTimerDirection_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2A2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnMaintenanceSignalConfig (IPHI_SetOtnMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x236;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnMaintenanceSignalConfig (IPHI_GetOtnMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x237;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexOMaintenanceSignalConfig (IPHI_SetFlexOMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x239;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOMaintenanceSignalConfig (IPHI_GetFlexOMaintenanceSignalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x23A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkMsiConsequentActionConfig (IPHI_GetOtnOhpSinkMsiConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkMsiConsequentActionConfig (IPHI_SetOtnOhpSinkMsiConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkCsfConsequentActionConfig (IPHI_GetOtnOhpSinkCsfConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkCsfConsequentActionConfig (IPHI_SetOtnOhpSinkCsfConsequentActionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOtucAis (IPHI_SetOtnOtucAis_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2AE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOtucAis (IPHI_GetOtnOtucAis_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2AF;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOverrideDefaultConfig (IPHI_SetOverrideDefaultConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1EE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLowSrLaneAttenuation (IPHI_GetLineEgressLowSrLaneAttenuation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x129;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLowSrLaneAttenuation (IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x128;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLowSrFilterCoefficients (IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 24;
	arg->header.Command = 0x11C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLowSrFilterCoefficients (IPHI_GetLineEgressLowSrFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x11D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLowSrLaneSkew (IPHI_SetLineEgressLowSrLaneSkew_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x120;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLowSrLaneSkew (IPHI_GetLineEgressLowSrLaneSkew_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x121;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrFilterCoefficients (IPHI_SetLineEgressHighSrFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 72;
	arg->header.Command = 0x11A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressHighSrFilterCoefficients (IPHI_GetLineEgressHighSrFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x11B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 64;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressHighSrLaneSkew (IPHI_GetLineEgressHighSrLaneSkew_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x11F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrLaneSkew (IPHI_SetLineEgressHighSrLaneSkew_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x11E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrPulseShaping (IPHI_SetLineEgressHighSrPulseShaping_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x122;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrPreEmphasis (IPHI_SetLineEgressHighSrPreEmphasis_arg_t *arg)
{
	arg->header.Length = 72;
	arg->header.Command = 0x124;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrLaneAmplitude (IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x126;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressHighSrLaneAmplitude (IPHI_GetLineEgressHighSrLaneAmplitude_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x127;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLaneReassignment (IPHI_SetLineEgressLaneReassignment_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x118;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLaneReassignment (IPHI_GetLineEgressLaneReassignment_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x119;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressHighSrPulseShaping (IPHI_GetLineEgressHighSrPulseShaping_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x123;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressHighSrPreEmphasis (IPHI_GetLineEgressHighSrPreEmphasis_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x125;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLaneMute (IPHI_SetLineEgressLaneMute_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x12C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLaneMute (IPHI_GetLineEgressLaneMute_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x12D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLanePolarity (IPHI_SetLineEgressLanePolarity_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x116;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLanePolarity (IPHI_GetLineEgressLanePolarity_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x117;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressHighSrFrequencyMaskBoost (IPHI_SetLineEgressHighSrFrequencyMaskBoost_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x20F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineEgressLaneAnalogAttenuation (IPHI_SetLineEgressLaneAnalogAttenuation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x224;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEgressLaneAnalogAttenuation (IPHI_GetLineEgressLaneAnalogAttenuation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2AD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetLineSymbolRate (IPHI_GetLineSymbolRate_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x23C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLTxFilter (IPHI_SetLTxFilter_arg_t *arg)
{
	arg->header.Length = 492;
	arg->header.Command = 0x2A8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLTxFilter (IPHI_GetLTxFilter_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 484;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressDspStatus (IPHI_GetLineIngressDspStatus_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x13F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 28;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressCcrBypass (IPHI_SetLineIngressCcrBypass_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x132;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressCcrBypass (IPHI_GetLineIngressCcrBypass_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x133;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressSkew (IPHI_SetLineIngressSkew_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x12E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressSkew (IPHI_GetLineIngressSkew_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x12F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressMatrixRotator (IPHI_SetLineIngressMatrixRotator_arg_t *arg)
{
	arg->header.Length = 28;
	arg->header.Command = 0x136;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressMatrixRotator (IPHI_GetLineIngressMatrixRotator_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x137;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressFleCdRange (IPHI_SetLineIngressFleCdRange_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x138;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressBcdFilter (IPHI_GetLineIngressBcdFilter_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x131;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressBcdFilter (IPHI_SetLineIngressBcdFilter_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x130;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetBcdPowerLim (IPHI_GetBcdPowerLim_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2B8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetBcdPowerLim (IPHI_SetBcdPowerLim_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x2B7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressBps (IPHI_SetLineIngressBps_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x134;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressBps (IPHI_GetLineIngressBps_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x135;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressAgcStatus (IPHI_GetLineIngressAgcStatus_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x13E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressAgcConfig (IPHI_SetLineIngressAgcConfig_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x13C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressAgcConfig (IPHI_GetLineIngressAgcConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x13D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressLosConfig (IPHI_SetLineIngressLosConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x13A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressLosConfig (IPHI_GetLineIngressLosConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x13B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressFleCdRange (IPHI_GetLineIngressFleCdRange_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x139;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetFFECoefficients (IPHI_GetFFECoefficients_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x29D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 260;
	arg->header.Reserved = 0;
}

void IPHI_SetLineIngressLosSource (IPHI_SetLineIngressLosSource_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2B4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineIngressLosSource (IPHI_GetLineIngressLosSource_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2B3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetRxSkewCalConfig (IPHI_SetRxSkewCalConfig_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x2BD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostEgressLanePolarity (IPHI_GetHostEgressLanePolarity_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x10D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostEgressLanePolarity (IPHI_SetHostEgressLanePolarity_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x10C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostHistogram (IPHI_GetHostHistogram_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x210;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 268;
	arg->header.Reserved = 0;
}

void IPHI_RelinkHostEgress (IPHI_RelinkHostEgress_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0xF6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostRxStatus (IPHI_GetHostRxStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x222;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 72;
	arg->header.Reserved = 0;
}

void IPHI_GetHostEgressLaneStatus (IPHI_GetHostEgressLaneStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0xF7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetHostPulseResponse (IPHI_GetHostPulseResponse_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x230;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 80;
	arg->header.Reserved = 0;
}

void IPHI_SetHostFastRelockMode (IPHI_SetHostFastRelockMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x299;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostFastRelockMode (IPHI_GetHostFastRelockMode_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x29E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostDemapPll (IPHI_SetHostDemapPll_arg_t *arg)
{
	arg->header.Length = 24;
	arg->header.Command = 0x2AB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostDemapPll (IPHI_GetHostDemapPll_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2AC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_GetEgressSmInformation (IPHI_GetEgressSmInformation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2BF;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 32;
	arg->header.Reserved = 0;
}

void IPHI_GetHostIngressLanePolarity (IPHI_GetHostIngressLanePolarity_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x111;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostIngressLanePolarity (IPHI_SetHostIngressLanePolarity_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x110;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetHostIngressLaneMute (IPHI_SetHostIngressLaneMute_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x114;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostIngressLaneMute (IPHI_GetHostIngressLaneMute_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x115;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostIngressFilterCoefficients (IPHI_SetHostIngressFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x112;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostIngressFilterCoefficients (IPHI_GetHostIngressFilterCoefficients_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x113;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_SetAutomaticHtxSquelch (IPHI_SetAutomaticHtxSquelch_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x29F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetAutomaticHtxSquelch (IPHI_GetAutomaticHtxSquelch_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2A0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourcePt (IPHI_SetOtnOhpSourcePt_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourcePt (IPHI_GetOtnOhpSourcePt_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkDdegThreshold (IPHI_SetOtnOhpSinkDdegThreshold_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x1B7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkDdegThreshold (IPHI_GetOtnOhpSinkDdegThreshold_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1B8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceFtfl (IPHI_SetOtnOhpSourceFtfl_arg_t *arg)
{
	arg->header.Length = 268;
	arg->header.Command = 0x1AB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceFtfl (IPHI_GetOtnOhpSourceFtfl_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1AC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 264;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpLayerReorder (IPHI_SetOtnOhpLayerReorder_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x19D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpLayerReorder (IPHI_GetOtnOhpLayerReorder_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x19E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkMode (IPHI_SetOtnOhpSinkMode_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1AD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkMode (IPHI_GetOtnOhpSinkMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1AE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpDmMode (IPHI_SetOtnOhpDmMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1BB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpDmMode (IPHI_GetOtnOhpDmMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1BC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_RunOtnOhpDm (IPHI_RunOtnOhpDm_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1BD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceBip8 (IPHI_SetOtnOhpSourceBip8_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x19F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceBdi (IPHI_SetOtnOhpSourceBdi_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x227;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceBeiBiae (IPHI_SetOtnOhpSourceBeiBiae_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x228;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceStat (IPHI_SetOtnOhpSourceStat_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x229;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceBip8 (IPHI_GetOtnOhpSourceBip8_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceBdi (IPHI_GetOtnOhpSourceBdi_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x22A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceBeiBiae (IPHI_GetOtnOhpSourceBeiBiae_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x22B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceStat (IPHI_GetOtnOhpSourceStat_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x22C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexOOhpSourceMode (IPHI_SetFlexOOhpSourceMode_arg_t *arg)
{
	arg->header.Length = 48;
	arg->header.Command = 0x1BE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOOhpSourceMode (IPHI_GetFlexOOhpSourceMode_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1BF;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 44;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexOOhpSinkFieldsExpected (IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *arg)
{
	arg->header.Length = 48;
	arg->header.Command = 0x1C0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOOhpSinkFieldsExpected (IPHI_GetFlexOOhpSinkFieldsExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1C1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 44;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexEOhpSinkFieldsExpected (IPHI_SetFlexEOhpSinkFieldsExpected_arg_t *arg)
{
	arg->header.Length = 48;
	arg->header.Command = 0x1C2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexEOhpSinkFieldsExpected (IPHI_GetFlexEOhpSinkFieldsExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1C3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 44;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexEOhpSinkFieldsAccepted (IPHI_GetFlexEOhpSinkFieldsAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x214;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 44;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceApsChannels (IPHI_SetOtnOhpSourceApsChannels_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1A3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceApsChannels (IPHI_GetOtnOhpSourceApsChannels_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceTti (IPHI_SetOtnOhpSourceTti_arg_t *arg)
{
	arg->header.Length = 76;
	arg->header.Command = 0x1A1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceTti (IPHI_GetOtnOhpSourceTti_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 72;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkTtiAccepted (IPHI_GetOtnOhpSinkTtiAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1FD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkTtiExpected (IPHI_GetOtnOhpSinkTtiExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1B0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 76;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkTtiExpected (IPHI_SetOtnOhpSinkTtiExpected_arg_t *arg)
{
	arg->header.Length = 84;
	arg->header.Command = 0x1AF;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkPtExpected (IPHI_GetOtnOhpSinkPtExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1FC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkPtExpected (IPHI_SetOtnOhpSinkPtExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1FB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkPtAccepted (IPHI_GetOtnOhpSinkPtAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1FE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkApsChannels (IPHI_GetOtnOhpSinkApsChannels_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1B2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkFtflAcceptedMask (IPHI_GetOtnOhpSinkFtflAcceptedMask_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x203;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 36;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkFtflAcceptedMask (IPHI_SetOtnOhpSinkFtflAcceptedMask_arg_t *arg)
{
	arg->header.Length = 44;
	arg->header.Command = 0x202;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkFtflAccepted (IPHI_GetOtnOhpSinkFtflAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x204;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 260;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSinkMsiExpected (IPHI_SetOtnOhpSinkMsiExpected_arg_t *arg)
{
	arg->header.Length = 100;
	arg->header.Command = 0x1FF;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkMsiExpected (IPHI_GetOtnOhpSinkMsiExpected_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x200;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 96;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSinkMsiAccepted (IPHI_GetOtnOhpSinkMsiAccepted_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x201;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 84;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceMsi (IPHI_SetOtnOhpSourceMsi_arg_t *arg)
{
	arg->header.Length = 92;
	arg->header.Command = 0x1A9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceMsi (IPHI_GetOtnOhpSourceMsi_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1AA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 88;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhpSourceCsf (IPHI_SetOtnOhpSourceCsf_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1A7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpSourceCsf (IPHI_GetOtnOhpSourceCsf_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1A8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOhaGlobalConfig (IPHI_SetOhaGlobalConfig_arg_t *arg)
{
	arg->header.Length = 28;
	arg->header.Command = 0x1C4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOhaGlobalConfig (IPHI_GetOhaGlobalConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1C5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_GetOhaGlobalStatus (IPHI_GetOhaGlobalStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1C6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_SetOtnOhaConfig (IPHI_SetOtnOhaConfig_arg_t *arg)
{
	arg->header.Length = 208;
	arg->header.Command = 0x1C8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhaConfig (IPHI_GetOtnOhaConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1C7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 200;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexeOhaConfig (IPHI_SetFlexeOhaConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x1D4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexeOhaConfig (IPHI_GetFlexeOhaConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1D3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetFlexoOhaConfig (IPHI_SetFlexoOhaConfig_arg_t *arg)
{
	arg->header.Length = 136;
	arg->header.Command = 0x1CE;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexoOhaConfig (IPHI_GetFlexoOhaConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1CD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 128;
	arg->header.Reserved = 0;
}

void IPHI_SetOhaFw (IPHI_SetOhaFw_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x256;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOhaFw (IPHI_GetOhaFw_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x257;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_LoadOhaFw (IPHI_LoadOhaFw_arg_t *arg)
{
	arg->header.Length = 360;
	arg->header.Command = 0x259;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOhaFwVersion (IPHI_GetOhaFwVersion_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x262;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOhaSnr (IPHI_GetOhaSnr_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2C0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_RestartOha (IPHI_RestartOha_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetEncryptionConfig (IPHI_SetEncryptionConfig_arg_t *arg)
{
	arg->header.Length = 24;
	arg->header.Command = 0x1E7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEncryptionConfig (IPHI_GetEncryptionConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1E8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_SetEncryptionKeySwitch (IPHI_SetEncryptionKeySwitch_arg_t *arg)
{
	arg->header.Length = 56;
	arg->header.Command = 0x1E9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEncryptionKeySwitch (IPHI_GetEncryptionKeySwitch_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1EA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_GetEncryptorStatus (IPHI_GetEncryptorStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1EB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 48;
	arg->header.Reserved = 0;
}

void IPHI_GetDecryptorStatus (IPHI_GetDecryptorStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2EB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 76;
	arg->header.Reserved = 0;
}

void IPHI_RunEncryptionSingleEntry (IPHI_RunEncryptionSingleEntry_arg_t *arg)
{
	arg->header.Length = 440;
	arg->header.Command = 0x1EC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 340;
	arg->header.Reserved = 0;
}

void IPHI_ClearEncryptionReplayAttackAlarm (IPHI_ClearEncryptionReplayAttackAlarm_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1ED;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetPcsTestPatternGeneratorConfig (IPHI_SetPcsTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsTestPatternGeneratorConfig (IPHI_GetPcsTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x180;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetPcsTestPatternCheckerConfig (IPHI_SetPcsTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x181;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsTestPatternCheckerConfig (IPHI_GetPcsTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x182;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtuServerTestPatternGeneratorConfig (IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtuServerTestPatternCheckerConfig (IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetCoreCfecTestPatternCheckerConfig (IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x18B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetCoreCfecTestPatternGeneratorConfig (IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x189;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetCoreCfecTestPatternCheckerConfig (IPHI_GetCoreCfecTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x18C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetCoreCfecTestPatternGeneratorConfig (IPHI_GetCoreCfecTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x18A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetLineCfecEvmTestPatternGeneratorConfig (IPHI_SetLineCfecEvmTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x191;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineCfecEvmTestPatternGeneratorConfig (IPHI_GetLineCfecEvmTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x192;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostUnframedTestPatternGeneratorConfig (IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x16D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedTestPatternGeneratorConfig (IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x16E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostUnframedTestPatternCheckerConfig (IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x16F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedTestPatternCheckerConfig (IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x170;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtuServerTestPatternGeneratorConfig (IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtuServerTestPatternCheckerConfig (IPHI_GetOtuServerTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetOtuClientTestPatternGeneratorConfig (IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x176;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetOtuClientTestPatternCheckerConfig (IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x178;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetOtuClientTestPatternGeneratorConfig (IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x177;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtuClientTestPatternCheckerConfig (IPHI_GetOtuClientTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x179;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostUnframedStandardPatternGeneratorConfig (IPHI_SetHostUnframedStandardPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x20D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedStandardPatternGeneratorConfig (IPHI_GetHostUnframedStandardPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x20E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_SetHostUnframedCustomPatternGeneratorConfig (IPHI_SetHostUnframedCustomPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 28;
	arg->header.Command = 0x171;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedCustomPatternGeneratorConfig (IPHI_GetHostUnframedCustomPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x172;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_SetHostUnframedCustomPatternCheckerConfig (IPHI_SetHostUnframedCustomPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 28;
	arg->header.Command = 0x173;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedCustomPatternCheckerConfig (IPHI_GetHostUnframedCustomPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x174;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_GetHostUnframedTestPatternCheckerStatistics (IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x175;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_SetLineSdfecUnframedTestPatternGeneratorConfig (IPHI_SetLineSdfecUnframedTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 84;
	arg->header.Command = 0x184;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineSdfecUnframedTestPatternGeneratorConfig (IPHI_GetLineSdfecUnframedTestPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x185;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 80;
	arg->header.Reserved = 0;
}

void IPHI_SetLineSdfecUnframedTestPatternCheckerConfig (IPHI_SetLineSdfecUnframedTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 20;
	arg->header.Command = 0x186;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineSdfecUnframedTestPatternCheckerConfig (IPHI_GetLineSdfecUnframedTestPatternCheckerConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x187;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_GetLineSdfecUnframedTestPatternCheckerCounters (IPHI_GetLineSdfecUnframedTestPatternCheckerCounters_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x188;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 164;
	arg->header.Reserved = 0;
}

void IPHI_SetLineSdfecCustomPatternGeneratorConfig (IPHI_SetLineSdfecCustomPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 396;
	arg->header.Command = 0x193;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineSdfecCustomPatternGeneratorConfig (IPHI_GetLineSdfecCustomPatternGeneratorConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x194;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 392;
	arg->header.Reserved = 0;
}

void IPHI_GetCoreCfecTestPatternCheckerStatistics (IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x212;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetIngressSmInformation (IPHI_GetIngressSmInformation_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x221;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 56;
	arg->header.Reserved = 0;
}

void IPHI_GetDisruptionTime (IPHI_GetDisruptionTime_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x23F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetIngressSmState (IPHI_GetIngressSmState_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x261;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetFawErrorStatistics (IPHI_GetFawErrorStatistics_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x165;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetErrorCorrectionStatistics (IPHI_GetErrorCorrectionStatistics_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x167;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 132;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsErrorStatistics (IPHI_GetPcsErrorStatistics_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x166;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 132;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsTestPatternCheckerStatistics (IPHI_GetPcsTestPatternCheckerStatistics_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x183;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetOtuTestPatternCheckerStatistics (IPHI_GetOtuTestPatternCheckerStatistics_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x17E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetEstimatedPreCfecBer (IPHI_GetEstimatedPreCfecBer_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x23B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_GetFawErrorStatisticsOccurrenceInfo (IPHI_GetFawErrorStatisticsOccurrenceInfo_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x241;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetPcsErrorStatisticsOccurrenceInfo (IPHI_GetPcsErrorStatisticsOccurrenceInfo_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x242;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetErrorCorrectionStatisticsOccurrenceInfo (IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x243;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetIngressFifoInformation (IPHI_GetIngressFifoInformation_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2BB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 64;
	arg->header.Reserved = 0;
}

void IPHI_GetEgressFifoInformation (IPHI_GetEgressFifoInformation_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2BC;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 108;
	arg->header.Reserved = 0;
}

void IPHI_GetFramerIngressFifoInformation (IPHI_GetFramerIngressFifoInformation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2B9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 28;
	arg->header.Reserved = 0;
}

void IPHI_GetFramerEgressFifoInformation (IPHI_GetFramerEgressFifoInformation_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2BA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetMaxFrameLength (IPHI_SetEthernetMaxFrameLength_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x19B;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetMaxFrameLength (IPHI_GetEthernetMaxFrameLength_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x19C;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetCounters (IPHI_GetEthernetCounters_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x169;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 140;
	arg->header.Reserved = 0;
}

void IPHI_ReadEthernetPacketTrap (IPHI_ReadEthernetPacketTrap_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x19A;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 264;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetPacketTrapConfig (IPHI_GetEthernetPacketTrapConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x199;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 40;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetPacketTrapConfig (IPHI_SetEthernetPacketTrapConfig_arg_t *arg)
{
	arg->header.Length = 48;
	arg->header.Command = 0x198;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetEthernetBjAmConfig (IPHI_SetEthernetBjAmConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x23D;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetBjAmConfig (IPHI_GetEthernetBjAmConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x23E;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnOhpAlarms (IPHI_GetOtnOhpAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x161;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 16;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnAlarms (IPHI_GetOtnAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x15F;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetOtnGmpAlarms (IPHI_GetOtnGmpAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x160;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetEthernetAlarms (IPHI_GetEthernetAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x162;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexOAlarms (IPHI_GetFlexOAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x163;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetFlexEAlarms (IPHI_GetFlexEAlarms_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x164;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_GetTemperature (IPHI_GetTemperature_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1E6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 20;
	arg->header.Reserved = 0;
}

void IPHI_ReadLinePowerSupply (IPHI_ReadLinePowerSupply_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0xF9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 188;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxCodes (IPHI_GetExtLrxCodes_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2C8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 84;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxLatency (IPHI_GetExtLrxLatency_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C6;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxPrefs (IPHI_GetExtLrxPrefs_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 144;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxState (IPHI_GetExtLrxState_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 36;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxStatus (IPHI_GetExtLrxStatus_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C2;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 244;
	arg->header.Reserved = 0;
}

void IPHI_SetExtLrxLatency (IPHI_SetExtLrxLatency_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2C7;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_SetExtLrxCalDelays (IPHI_SetExtLrxCalDelays_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x2CB;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetExtLrxCalDelays (IPHI_GetExtLrxCalDelays_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2CD;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_RunDiagnosticUnitCapture (IPHI_RunDiagnosticUnitCapture_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1D9;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetPllStatus (IPHI_GetPllStatus_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x1F8;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 76;
	arg->header.Reserved = 0;
}

void IPHI_GetDiagnosticUnitCaptureData (IPHI_GetDiagnosticUnitCaptureData_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x1DA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 392;
	arg->header.Reserved = 0;
}

void IPHI_ReleaseDiagnosticUnit (IPHI_ReleaseDiagnosticUnit_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x238;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetLineOpticalChannelMonitorsAll (IPHI_GetLineOpticalChannelMonitorsAll_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x141;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 168;
	arg->header.Reserved = 0;
}

void IPHI_GetLineOpticalChannelMonitorsItem (IPHI_GetLineOpticalChannelMonitorsItem_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x140;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetOpticalMonitorsConfig (IPHI_SetOpticalMonitorsConfig_arg_t *arg)
{
	arg->header.Length = 76;
	arg->header.Command = 0x219;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetOpticalMonitorsConfig (IPHI_GetOpticalMonitorsConfig_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2B0;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetOsnrCalibrationTable (IPHI_GetOsnrCalibrationTable_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x2A3;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 68;
	arg->header.Reserved = 0;
}

void IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo (IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x240;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 112;
	arg->header.Reserved = 0;
}

void IPHI_GetOpticalMonitorAngle (IPHI_GetOpticalMonitorAngle_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2B1;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

void IPHI_GetLineEsnr (IPHI_GetLineEsnr_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2DA;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_ControlAvs (IPHI_ControlAvs_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x211;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 24;
	arg->header.Reserved = 0;
}

void IPHI_ArmAvsBoost (IPHI_ArmAvsBoost_arg_t *arg)
{
	arg->header.Length = 16;
	arg->header.Command = 0x2C4;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetAvsBoostConfig (IPHI_GetAvsBoostConfig_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x2C5;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 12;
	arg->header.Reserved = 0;
}

void IPHI_SetMonitorClocks (IPHI_SetMonitorClocks_arg_t *arg)
{
	arg->header.Length = 12;
	arg->header.Command = 0x217;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 4;
	arg->header.Reserved = 0;
}

void IPHI_GetMonitorClocks (IPHI_GetMonitorClocks_arg_t *arg)
{
	arg->header.Length = 8;
	arg->header.Command = 0x218;
	arg->header.Tag = 0;
	arg->header.MaxResponse = 8;
	arg->header.Reserved = 0;
}

} /* namespace iphi::dsp::canopus */
} /* namespace iphi::dsp */
} /* namespace iphi */