/*
####################################################
#          Copyright (c) 2021 Inphi Corp.          #
####################################################
####################################################
#                Inphi Confidential                #
####################################################
*/
#pragma once

#include <stdint.h>

#define IPHI_DENEB_API_ARG_SIZE sizeof(DenebApi_arg_t)
#define IPHI_DENEB_API_RSP_SIZE sizeof(DenebApi_rsp_t)

namespace iphi {
namespace dsp {
namespace deneb {

// Generic ArgHeader Struct
typedef struct __attribute__ ((__packed__))
{
	// uint16_t	ProtocolBytes;	// 1b (R/W) + 3b (OP) + 7b (burst length) + 5b (reserved)
	uint16_t	Length;
	uint16_t	Command;
	uint16_t	MaxResponse;
	uint8_t	Tag;
	uint8_t	Reserved;
} ArgHeader;

// Generic RspHeader Struct
typedef struct __attribute__ ((__packed__))
{
	// uint16_t	ProtocolBytes;	// 1b (R/W) + 3b (OP) + 7b (burst length) + 5b (reserved)
	uint16_t	Length;
	uint8_t	Status;
	uint8_t	Info;
} RspHeader;


// Definitions for each API

typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	data[504];
} IPHI_Echo_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	data[504];
} IPHI_Echo_rsp_t;

void IPHI_Echo (IPHI_Echo_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	bRoutineSelect;
	uint8_t	bAction;
	uint8_t	aReserved[4];
} IPHI_ControlTask_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	bState;
	uint8_t	aReserved[2];
} IPHI_ControlTask_rsp_t;

void IPHI_ControlTask (IPHI_ControlTask_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	processorId;
	uint8_t	aReserved[3];
} IPHI_ExceptionBacktrace_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	exception_cause;
	uint32_t	backtrace[31];
	uint32_t	reserved_0;
} IPHI_ExceptionBacktrace_rsp_t;

void IPHI_ExceptionBacktrace (IPHI_ExceptionBacktrace_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	action;
} IPHI_Hlupgrade_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_Hlupgrade_rsp_t;

void IPHI_Hlupgrade (IPHI_Hlupgrade_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineSymbolRate_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	line_ingress_symbol_rate;
	uint16_t	line_egress_symbol_rate;
} IPHI_GetLineSymbolRate_rsp_t;

void IPHI_GetLineSymbolRate (IPHI_GetLineSymbolRate_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint32_t	address;
} IPHI_ReadRegister_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	value;
} IPHI_ReadRegister_rsp_t;

void IPHI_ReadRegister (IPHI_ReadRegister_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint32_t	address;
	uint32_t	value;
} IPHI_WriteRegister_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	status;
} IPHI_WriteRegister_rsp_t;

void IPHI_WriteRegister (IPHI_WriteRegister_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint32_t	address;
	uint32_t	value;
	uint32_t	mask;
} IPHI_UpdateOneRegister_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_UpdateOneRegister_rsp_t;

void IPHI_UpdateOneRegister (IPHI_UpdateOneRegister_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_ReadFirmwareInformation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	dFirmwareVersion;
	uint8_t	aGitHash[12];
	uint8_t	aCpiosGitHash[12];
	uint8_t	sun_git_hash[12];
	uint8_t	pll_sw_git_hash[12];
	uint8_t	api_hash[12];
	uint8_t	aRm[4];
	uint8_t	aDate[6];
	uint8_t	bReserved;
} IPHI_ReadFirmwareInformation_rsp_t;

void IPHI_ReadFirmwareInformation (IPHI_ReadFirmwareInformation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	gpio_id;
} IPHI_GetGpioMap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	register_addr;
	uint8_t	bit_number;
	uint8_t	gpio_direction;
} IPHI_GetGpioMap_rsp_t;

void IPHI_GetGpioMap (IPHI_GetGpioMap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint32_t	register_addr;
	uint8_t	gpio_id;
	uint8_t	bit_number;
	uint8_t	gpio_direction;
} IPHI_SetGpioMap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetGpioMap_rsp_t;

void IPHI_SetGpioMap (IPHI_SetGpioMap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	gpio_id;
} IPHI_GetGpio_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	gpio_direction;
	uint8_t	gpio_status;
} IPHI_GetGpio_rsp_t;

void IPHI_GetGpio (IPHI_GetGpio_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	gpio_id;
	uint8_t	gpio_direction;
	uint8_t	gpio_status;
} IPHI_SetGpio_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetGpio_rsp_t;

void IPHI_SetGpio (IPHI_SetGpio_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetChipId_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	chip_id;
} IPHI_GetChipId_rsp_t;

void IPHI_GetChipId (IPHI_GetChipId_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCanopusCfecCompatibilityMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	enable;
} IPHI_GetCanopusCfecCompatibilityMode_rsp_t;

void IPHI_GetCanopusCfecCompatibilityMode (IPHI_GetCanopusCfecCompatibilityMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	enable;
} IPHI_SetCanopusCfecCompatibilityMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetCanopusCfecCompatibilityMode_rsp_t;

void IPHI_SetCanopusCfecCompatibilityMode (IPHI_SetCanopusCfecCompatibilityMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	reserved_0;
	uint8_t	line_fec;
	uint8_t	line_modulation;
	uint32_t	bcd_mode;
	uint8_t	ltx_osr;
	uint8_t	lrx_osr;
	uint32_t	reserved_1;
	uint8_t	signal_type[4];
	uint8_t	line_mapping[4];
	uint8_t	host_modulation;
} IPHI_SetTransceiverMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetTransceiverMode_rsp_t;

void IPHI_SetTransceiverMode (IPHI_SetTransceiverMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lpbk_mode;
	uint8_t	channel;
	uint8_t	enable;
} IPHI_SetLoopbackMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLoopbackMode_rsp_t;

void IPHI_SetLoopbackMode (IPHI_SetLoopbackMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lpbk_mode;
	uint8_t	channel;
} IPHI_GetLoopbackMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	enable;
} IPHI_GetLoopbackMode_rsp_t;

void IPHI_GetLoopbackMode (IPHI_GetLoopbackMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	hrx_mapping[4];
	uint8_t	htx_mapping[4];
} IPHI_SetHostBallMap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostBallMap_rsp_t;

void IPHI_SetHostBallMap (IPHI_SetHostBallMap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	signal_type;
} IPHI_SetHostDynamicReprovisioning_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostDynamicReprovisioning_rsp_t;

void IPHI_SetHostDynamicReprovisioning (IPHI_SetHostDynamicReprovisioning_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetTransceiverMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	line_fec;
	uint8_t	line_modulation;
	uint32_t	line_symbol_rate;
	uint32_t	bcd_mode;
	uint8_t	ltx_osr;
	uint8_t	lrx_osr;
	uint32_t	reserved_0;
	uint8_t	signal_type[4];
	uint8_t	line_mapping[4];
	uint8_t	host_modulation;
} IPHI_GetTransceiverMode_rsp_t;

void IPHI_GetTransceiverMode (IPHI_GetTransceiverMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetHostBallMap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	hrx_mapping[4];
	uint8_t	htx_mapping[4];
} IPHI_GetHostBallMap_rsp_t;

void IPHI_GetHostBallMap (IPHI_GetHostBallMap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	trigger_source;
	uint8_t	interval;
} IPHI_SetOpticalMonitorTriggerSource_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOpticalMonitorTriggerSource_rsp_t;

void IPHI_SetOpticalMonitorTriggerSource (IPHI_SetOpticalMonitorTriggerSource_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	trigger_source;
} IPHI_SetPerformanceMonitorTriggerSource_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPerformanceMonitorTriggerSource_rsp_t;

void IPHI_SetPerformanceMonitorTriggerSource (IPHI_SetPerformanceMonitorTriggerSource_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetOpticalMonitorTriggerSource_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	trigger_source;
	uint8_t	interval;
} IPHI_GetOpticalMonitorTriggerSource_rsp_t;

void IPHI_GetOpticalMonitorTriggerSource (IPHI_GetOpticalMonitorTriggerSource_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetPerformanceMonitorTriggerSource_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	trigger_source;
} IPHI_GetPerformanceMonitorTriggerSource_rsp_t;

void IPHI_GetPerformanceMonitorTriggerSource (IPHI_GetPerformanceMonitorTriggerSource_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_TriggerMonitors_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_TriggerMonitors_rsp_t;

void IPHI_TriggerMonitors (IPHI_TriggerMonitors_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	mode;
} IPHI_SetPcsMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPcsMode_rsp_t;

void IPHI_SetPcsMode (IPHI_SetPcsMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetPcsMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mode;
} IPHI_GetPcsMode_rsp_t;

void IPHI_GetPcsMode (IPHI_GetPcsMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	action;
} IPHI_ReStartLineIngressDsp_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_ReStartLineIngressDsp_rsp_t;

void IPHI_ReStartLineIngressDsp (IPHI_ReStartLineIngressDsp_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	path;
} IPHI_ResetTransceiver_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_ResetTransceiver_rsp_t;

void IPHI_ResetTransceiver (IPHI_ResetTransceiver_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetFlexOMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	maintenance_signal;
} IPHI_GetFlexOMaintenanceSignalConfig_rsp_t;

void IPHI_GetFlexOMaintenanceSignalConfig (IPHI_GetFlexOMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	maintenance_signal;
} IPHI_SetFlexOMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexOMaintenanceSignalConfig_rsp_t;

void IPHI_SetFlexOMaintenanceSignalConfig (IPHI_SetFlexOMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetOtnMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	maintenance_signal;
} IPHI_GetOtnMaintenanceSignalConfig_rsp_t;

void IPHI_GetOtnMaintenanceSignalConfig (IPHI_GetOtnMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	maintenance_signal;
} IPHI_SetOtnMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnMaintenanceSignalConfig_rsp_t;

void IPHI_SetOtnMaintenanceSignalConfig (IPHI_SetOtnMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	clients[4];
} IPHI_SetClientSwap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetClientSwap_rsp_t;

void IPHI_SetClientSwap (IPHI_SetClientSwap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
} IPHI_GetClientSwap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	clients[4];
} IPHI_GetClientSwap_rsp_t;

void IPHI_GetClientSwap (IPHI_GetClientSwap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	bypass_correction_enable;
	uint8_t	bypass_indication_enable;
} IPHI_SetEthernetFec_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetFec_rsp_t;

void IPHI_SetEthernetFec (IPHI_SetEthernetFec_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetEthernetFec_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	bypass_correction_enable;
	uint8_t	bypass_indication_enable;
} IPHI_GetEthernetFec_rsp_t;

void IPHI_GetEthernetFec (IPHI_GetEthernetFec_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	hardware_pin_select;
	uint8_t	ddeg_bus;
	uint8_t	dtim_bus;
	uint8_t	diae_bus;
	uint8_t	dbiae_bus;
	uint8_t	dbdi_bus;
	uint8_t	dltc_bus;
	uint8_t	dais_bus;
	uint8_t	doci_bus;
	uint8_t	dlck_bus;
	uint8_t	dmsim;
	uint8_t	dplm;
	uint8_t	dcsf;
} IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig (IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	hardware_pin_select;
} IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	ddeg_bus;
	uint8_t	dtim_bus;
	uint8_t	diae_bus;
	uint8_t	dbiae_bus;
	uint8_t	dbdi_bus;
	uint8_t	dltc_bus;
	uint8_t	dais_bus;
	uint8_t	doci_bus;
	uint8_t	dlck_bus;
	uint8_t	dmsim;
	uint8_t	dplm;
	uint8_t	dcsf;
} IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig (IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
	uint8_t	otu_dloflane;
	uint8_t	otu_dlol;
	uint8_t	otu_dlof;
	uint8_t	otu_dlom;
} IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetOtnHardwareAlarmsInterfacesConfig (IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
} IPHI_GetOtnHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	otu_dloflane;
	uint8_t	otu_dlol;
	uint8_t	otu_dlof;
	uint8_t	otu_dlom;
} IPHI_GetOtnHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetOtnHardwareAlarmsInterfacesConfig (IPHI_GetOtnHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	hardware_pin_select;
	uint8_t	odu_map1_dloflom;
	uint8_t	odu_map2_dloflom;
	uint8_t	gmp_host_dloomfi;
	uint8_t	gmp_map1_dloomfi;
	uint8_t	gmp_map2_dloomfi;
} IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig (IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	hardware_pin_select;
} IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	odu_map1_dloflom;
	uint8_t	odu_map2_dloflom;
	uint8_t	gmp_host_dloomfi;
	uint8_t	gmp_map1_dloomfi;
	uint8_t	gmp_map2_dloomfi;
} IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig (IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
	uint8_t	pcs_align_status_n;
	uint8_t	pcs_lf_detected;
	uint8_t	pcs_rf_detected;
	uint8_t	pcs_hi_ber;
	uint8_t	pcs_hi_ser;
	uint8_t	pcs257_am_lock_n;
	uint8_t	pcs66_block_lock_n;
	uint8_t	pcs66_am_lock_n;
} IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetEthernetHardwareAlarmsInterfacesConfig (IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
} IPHI_GetEthernetHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	pcs_align_status_n;
	uint8_t	pcs_lf_detected;
	uint8_t	pcs_rf_detected;
	uint8_t	pcs_hi_ber;
	uint8_t	pcs_hi_ser;
	uint8_t	pcs257_am_lock_n;
	uint8_t	pcs66_block_lock_n;
	uint8_t	pcs66_am_lock_n;
} IPHI_GetEthernetHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetEthernetHardwareAlarmsInterfacesConfig (IPHI_GetEthernetHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
	uint8_t	hardware_pin_select;
} IPHI_GetFlexOHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	flexo_dlol;
	uint8_t	flexo_dlom;
	uint8_t	flexo_dloflom;
	uint8_t	flexo_drdi;
	uint8_t	flexo_dgidm;
	uint8_t	flexo_dpmm;
} IPHI_GetFlexOHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetFlexOHardwareAlarmsInterfacesConfig (IPHI_GetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
	uint8_t	hardware_pin_select;
	uint8_t	flexo_dlol;
	uint8_t	flexo_dlom;
	uint8_t	flexo_dloflom;
	uint8_t	flexo_drdi;
	uint8_t	flexo_dgidm;
	uint8_t	flexo_dpmm;
} IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexOHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetFlexOHardwareAlarmsInterfacesConfig (IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
} IPHI_GetFlexEHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	flexe_drdi;
	uint8_t	flexe_dgidm;
	uint8_t	flexe_dpmm;
	uint8_t	flexe_dlof;
	uint8_t	flexe_dlom;
} IPHI_GetFlexEHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_GetFlexEHardwareAlarmsInterfacesConfig (IPHI_GetFlexEHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	hardware_pin_select;
	uint8_t	flexe_drdi;
	uint8_t	flexe_dgidm;
	uint8_t	flexe_dpmm;
	uint8_t	flexe_dlof;
	uint8_t	flexe_dlom;
} IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexEHardwareAlarmsInterfacesConfig_rsp_t;

void IPHI_SetFlexEHardwareAlarmsInterfacesConfig (IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	gmp_dloomfi_ca_enable;
	uint8_t	ohp_dplm_ca_enable;
} IPHI_SetGmpConsequentActionConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetGmpConsequentActionConfig_rsp_t;

void IPHI_SetGmpConsequentActionConfig (IPHI_SetGmpConsequentActionConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetGmpConsequentActionConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	gmp_dloomfi_ca_enable;
	uint8_t	ohp_dplm_ca_enable;
} IPHI_GetGmpConsequentActionConfig_rsp_t;

void IPHI_GetGmpConsequentActionConfig (IPHI_GetGmpConsequentActionConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	pcs_lf_detected_ca_enable;
	uint8_t	pcs_rf_detected_ca_enable;
	uint8_t	pcs_hi_ber_ca_enable;
	uint8_t	pcs_hi_ser_ca_enable;
} IPHI_SetEthernetConsequentActionsConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetConsequentActionsConfig_rsp_t;

void IPHI_SetEthernetConsequentActionsConfig (IPHI_SetEthernetConsequentActionsConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEthernetConsequentActionsConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	pcs_lf_detected_ca_enable;
	uint8_t	pcs_rf_detected_ca_enable;
	uint8_t	pcs_hi_ber_ca_enable;
	uint8_t	pcs_hi_ser_ca_enable;
} IPHI_GetEthernetConsequentActionsConfig_rsp_t;

void IPHI_GetEthernetConsequentActionsConfig (IPHI_GetEthernetConsequentActionsConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
	uint8_t	flexo_drdi_ca_enable;
	uint8_t	flexo_dgidm_ca_enable;
	uint8_t	flexo_dpmm_ca_enable;
} IPHI_SetFlexOConsequentActionsConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexOConsequentActionsConfig_rsp_t;

void IPHI_SetFlexOConsequentActionsConfig (IPHI_SetFlexOConsequentActionsConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
} IPHI_GetFlexOConsequentActionsConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	flexo_drdi_ca_enable;
	uint8_t	flexo_dgidm_ca_enable;
	uint8_t	flexo_dpmm_ca_enable;
} IPHI_GetFlexOConsequentActionsConfig_rsp_t;

void IPHI_GetFlexOConsequentActionsConfig (IPHI_GetFlexOConsequentActionsConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	ca_enable;
} IPHI_SetEnableConsequentActions_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEnableConsequentActions_rsp_t;

void IPHI_SetEnableConsequentActions (IPHI_SetEnableConsequentActions_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEnableConsequentActions_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	ca_enable;
} IPHI_GetEnableConsequentActions_rsp_t;

void IPHI_GetEnableConsequentActions (IPHI_GetEnableConsequentActions_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	egress_maintenance_signal;
	uint8_t	ingress_maintenance_signal;
} IPHI_SetEthernetMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetMaintenanceSignalConfig_rsp_t;

void IPHI_SetEthernetMaintenanceSignalConfig (IPHI_SetEthernetMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetEthernetMaintenanceSignalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	egress_maintenance_signal;
	uint8_t	ingress_maintenance_signal;
} IPHI_GetEthernetMaintenanceSignalConfig_rsp_t;

void IPHI_GetEthernetMaintenanceSignalConfig (IPHI_GetEthernetMaintenanceSignalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpPmCounters_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	near_ebc_count;
	uint64_t	far_ebc_count;
	uint8_t	near_ds;
	uint8_t	far_ds;
} IPHI_GetOtnOhpPmCounters_rsp_t;

void IPHI_GetOtnOhpPmCounters (IPHI_GetOtnOhpPmCounters_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel_sync[4];
} IPHI_SetFlexoGroupConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexoGroupConfig_rsp_t;

void IPHI_SetFlexoGroupConfig (IPHI_SetFlexoGroupConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetFlexoGroupConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	channel_sync[4];
} IPHI_GetFlexoGroupConfig_rsp_t;

void IPHI_GetFlexoGroupConfig (IPHI_GetFlexoGroupConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
} IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	phy_map_accepted[8];
	uint32_t	gid_accepted;
	uint8_t	pid_accepted;
	uint8_t	avail_accepted;
} IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t;

void IPHI_GetFlexOOhpSinkFieldsAccepted (IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint64_t	frame_pause_source_address;
	uint64_t	frame_pause_destination_address;
	uint8_t	frame_pause_enable;
	uint8_t	frame_pause_time_override_enable;
	uint16_t	frame_pause_time_override_value;
	uint8_t	frame_pause_gap_override_enable;
	uint8_t	frame_pause_gap_override_value;
} IPHI_SetPcsFramePauseConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPcsFramePauseConfig_rsp_t;

void IPHI_SetPcsFramePauseConfig (IPHI_SetPcsFramePauseConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetPcsFramePauseConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	frame_pause_source_address;
	uint64_t	frame_pause_destination_address;
	uint8_t	frame_pause_enable;
	uint8_t	frame_pause_time_override_enable;
	uint16_t	frame_pause_time_override_value;
	uint8_t	frame_pause_gap_override_enable;
	uint8_t	frame_pause_gap_override_value;
} IPHI_GetPcsFramePauseConfig_rsp_t;

void IPHI_GetPcsFramePauseConfig (IPHI_GetPcsFramePauseConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	param_index;
	uint32_t	value;
} IPHI_SetOverrideDefaultConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOverrideDefaultConfig_rsp_t;

void IPHI_SetOverrideDefaultConfig (IPHI_SetOverrideDefaultConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLaneAnalogAttenuation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	attenuation;
} IPHI_GetLineEgressLaneAnalogAttenuation_rsp_t;

void IPHI_GetLineEgressLaneAnalogAttenuation (IPHI_GetLineEgressLaneAnalogAttenuation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	attenuation;
} IPHI_SetLineEgressLaneAnalogAttenuation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLaneAnalogAttenuation_rsp_t;

void IPHI_SetLineEgressLaneAnalogAttenuation (IPHI_SetLineEgressLaneAnalogAttenuation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLowSrLaneAttenuation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	attenuation;
} IPHI_GetLineEgressLowSrLaneAttenuation_rsp_t;

void IPHI_GetLineEgressLowSrLaneAttenuation (IPHI_GetLineEgressLowSrLaneAttenuation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint16_t	attenuation;
} IPHI_SetLineEgressLowSrLaneAttenuation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLowSrLaneAttenuation_rsp_t;

void IPHI_SetLineEgressLowSrLaneAttenuation (IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint16_t	coefficients[7];
} IPHI_SetLineEgressLowSrFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLowSrFilterCoefficients_rsp_t;

void IPHI_SetLineEgressLowSrFilterCoefficients (IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLowSrFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	coefficients[7];
} IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t;

void IPHI_GetLineEgressLowSrFilterCoefficients (IPHI_GetLineEgressLowSrFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	int16_t	skew;
	int16_t	reserved;
} IPHI_SetLineEgressLowSrLaneSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLowSrLaneSkew_rsp_t;

void IPHI_SetLineEgressLowSrLaneSkew (IPHI_SetLineEgressLowSrLaneSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLowSrLaneSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int16_t	skew;
	int16_t	reserved;
} IPHI_GetLineEgressLowSrLaneSkew_rsp_t;

void IPHI_GetLineEgressLowSrLaneSkew (IPHI_GetLineEgressLowSrLaneSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	coefficients[60];
} IPHI_SetLineEgressHighSrFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrFilterCoefficients_rsp_t;

void IPHI_SetLineEgressHighSrFilterCoefficients (IPHI_SetLineEgressHighSrFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressHighSrFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	coefficients[60];
} IPHI_GetLineEgressHighSrFilterCoefficients_rsp_t;

void IPHI_GetLineEgressHighSrFilterCoefficients (IPHI_GetLineEgressHighSrFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressHighSrLaneSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int16_t	skew;
} IPHI_GetLineEgressHighSrLaneSkew_rsp_t;

void IPHI_GetLineEgressHighSrLaneSkew (IPHI_GetLineEgressHighSrLaneSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	int16_t	skew;
} IPHI_SetLineEgressHighSrLaneSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrLaneSkew_rsp_t;

void IPHI_SetLineEgressHighSrLaneSkew (IPHI_SetLineEgressHighSrLaneSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	roll_off_factor;
	uint8_t	pulse_shaping_filter;
} IPHI_SetLineEgressHighSrPulseShaping_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrPulseShaping_rsp_t;

void IPHI_SetLineEgressHighSrPulseShaping (IPHI_SetLineEgressHighSrPulseShaping_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	coefficients[60];
	uint8_t	enable;
} IPHI_SetLineEgressHighSrPreEmphasis_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrPreEmphasis_rsp_t;

void IPHI_SetLineEgressHighSrPreEmphasis (IPHI_SetLineEgressHighSrPreEmphasis_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint16_t	amplitude;
} IPHI_SetLineEgressHighSrLaneAmplitude_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrLaneAmplitude_rsp_t;

void IPHI_SetLineEgressHighSrLaneAmplitude (IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressHighSrLaneAmplitude_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	amplitude;
} IPHI_GetLineEgressHighSrLaneAmplitude_rsp_t;

void IPHI_GetLineEgressHighSrLaneAmplitude (IPHI_GetLineEgressHighSrLaneAmplitude_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane_0;
	uint8_t	lane_1;
	uint8_t	lane_2;
	uint8_t	lane_3;
} IPHI_SetLineEgressLaneReassignment_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLaneReassignment_rsp_t;

void IPHI_SetLineEgressLaneReassignment (IPHI_SetLineEgressLaneReassignment_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineEgressLaneReassignment_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	lane_0;
	uint8_t	lane_1;
	uint8_t	lane_2;
	uint8_t	lane_3;
} IPHI_GetLineEgressLaneReassignment_rsp_t;

void IPHI_GetLineEgressLaneReassignment (IPHI_GetLineEgressLaneReassignment_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressHighSrPulseShaping_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	roll_off_factor;
	uint8_t	pulse_shaping_filter;
} IPHI_GetLineEgressHighSrPulseShaping_rsp_t;

void IPHI_GetLineEgressHighSrPulseShaping (IPHI_GetLineEgressHighSrPulseShaping_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressHighSrPreEmphasis_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	coefficients[60];
	uint8_t	enable;
} IPHI_GetLineEgressHighSrPreEmphasis_rsp_t;

void IPHI_GetLineEgressHighSrPreEmphasis (IPHI_GetLineEgressHighSrPreEmphasis_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	mute;
} IPHI_SetLineEgressLaneMute_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLaneMute_rsp_t;

void IPHI_SetLineEgressLaneMute (IPHI_SetLineEgressLaneMute_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLaneMute_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mute;
} IPHI_GetLineEgressLaneMute_rsp_t;

void IPHI_GetLineEgressLaneMute (IPHI_GetLineEgressLaneMute_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	polarity;
} IPHI_SetLineEgressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressLanePolarity_rsp_t;

void IPHI_SetLineEgressLanePolarity (IPHI_SetLineEgressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineEgressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	polarity;
} IPHI_GetLineEgressLanePolarity_rsp_t;

void IPHI_GetLineEgressLanePolarity (IPHI_GetLineEgressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	frequency_bin;
	int8_t	gain;
	uint8_t	frequency_mask_width;
} IPHI_SetLineEgressHighSrFrequencyMaskBoost_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineEgressHighSrFrequencyMaskBoost_rsp_t;

void IPHI_SetLineEgressHighSrFrequencyMaskBoost (IPHI_SetLineEgressHighSrFrequencyMaskBoost_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetIngressSmState_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	state;
} IPHI_GetIngressSmState_rsp_t;

void IPHI_GetIngressSmState (IPHI_GetIngressSmState_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressDspStatus_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	amplitude_hi;
	uint16_t	amplitude_hq;
	uint16_t	amplitude_vi;
	uint16_t	amplitude_vq;
	uint16_t	mse_hi;
	uint16_t	mse_hq;
	uint16_t	mse_vi;
	uint16_t	mse_vq;
	int8_t	cg_h;
	int8_t	cg_v;
	uint16_t	evm_h;
	uint16_t	evm_v;
} IPHI_GetLineIngressDspStatus_rsp_t;

void IPHI_GetLineIngressDspStatus (IPHI_GetLineIngressDspStatus_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	enable;
} IPHI_SetLineIngressCcrBypass_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressCcrBypass_rsp_t;

void IPHI_SetLineIngressCcrBypass (IPHI_SetLineIngressCcrBypass_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressCcrBypass_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	enable;
} IPHI_GetLineIngressCcrBypass_rsp_t;

void IPHI_GetLineIngressCcrBypass (IPHI_GetLineIngressCcrBypass_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	polarization;
	int16_t	skew_phase_i;
} IPHI_SetLineIngressSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressSkew_rsp_t;

void IPHI_SetLineIngressSkew (IPHI_SetLineIngressSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	polarization;
} IPHI_GetLineIngressSkew_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int16_t	skew_phase_i;
} IPHI_GetLineIngressSkew_rsp_t;

void IPHI_GetLineIngressSkew (IPHI_GetLineIngressSkew_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	coefficients[16];
	uint8_t	mtr_mode;
	uint8_t	bypass;
} IPHI_SetLineIngressMatrixRotator_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressMatrixRotator_rsp_t;

void IPHI_SetLineIngressMatrixRotator (IPHI_SetLineIngressMatrixRotator_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressMatrixRotator_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	coefficients[16];
	uint8_t	mtr_mode;
	uint8_t	bypass;
} IPHI_GetLineIngressMatrixRotator_rsp_t;

void IPHI_GetLineIngressMatrixRotator (IPHI_GetLineIngressMatrixRotator_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	int32_t	min_cd;
	int32_t	max_cd;
} IPHI_SetLineIngressFleCdRange_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressFleCdRange_rsp_t;

void IPHI_SetLineIngressFleCdRange (IPHI_SetLineIngressFleCdRange_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressBcdFilter_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	roll_off_factor;
	uint8_t	pulse_shaping_filter;
} IPHI_GetLineIngressBcdFilter_rsp_t;

void IPHI_GetLineIngressBcdFilter (IPHI_GetLineIngressBcdFilter_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	roll_off_factor;
	uint8_t	pulse_shaping_filter;
} IPHI_SetLineIngressBcdFilter_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressBcdFilter_rsp_t;

void IPHI_SetLineIngressBcdFilter (IPHI_SetLineIngressBcdFilter_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	window_h;
	uint8_t	window_v;
	uint8_t	bypass;
} IPHI_SetLineIngressBps_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressBps_rsp_t;

void IPHI_SetLineIngressBps (IPHI_SetLineIngressBps_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressBps_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	window_h;
	uint8_t	window_v;
	uint8_t	bypass;
} IPHI_GetLineIngressBps_rsp_t;

void IPHI_GetLineIngressBps (IPHI_GetLineIngressBps_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressAgcStatus_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	amplitude_hi;
	uint16_t	amplitude_hq;
	uint16_t	amplitude_vi;
	uint16_t	amplitude_vq;
	uint16_t	gain_hi;
	uint16_t	gain_hq;
	uint16_t	gain_vi;
	uint16_t	gain_vq;
} IPHI_GetLineIngressAgcStatus_rsp_t;

void IPHI_GetLineIngressAgcStatus (IPHI_GetLineIngressAgcStatus_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	signal_reference;
	uint16_t	signal_gain;
	uint16_t	signal_max;
	uint16_t	signal_min;
	uint8_t	enable;
} IPHI_SetLineIngressAgcConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressAgcConfig_rsp_t;

void IPHI_SetLineIngressAgcConfig (IPHI_SetLineIngressAgcConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineIngressAgcConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_reference;
	uint16_t	signal_gain;
	uint16_t	signal_max;
	uint16_t	signal_min;
	uint8_t	enable;
} IPHI_GetLineIngressAgcConfig_rsp_t;

void IPHI_GetLineIngressAgcConfig (IPHI_GetLineIngressAgcConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	uint8_t	signal_detect_dn;
	uint8_t	signal_detect_up;
	uint8_t	signal_detect_high;
	uint8_t	mode;
	uint8_t	enable;
} IPHI_SetLineIngressLosConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineIngressLosConfig_rsp_t;

void IPHI_SetLineIngressLosConfig (IPHI_SetLineIngressLosConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetLineIngressLosConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_detect_dn;
	uint8_t	signal_detect_up;
	uint8_t	signal_detect_high;
	uint8_t	mode;
	uint8_t	enable;
} IPHI_GetLineIngressLosConfig_rsp_t;

void IPHI_GetLineIngressLosConfig (IPHI_GetLineIngressLosConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineIngressFleCdRange_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int32_t	min_cd;
	int32_t	max_cd;
} IPHI_GetLineIngressFleCdRange_rsp_t;

void IPHI_GetLineIngressFleCdRange (IPHI_GetLineIngressFleCdRange_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetHostFastRelockMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	fast_relock_mode;
	uint8_t	fast_relock_enabled;
} IPHI_GetHostFastRelockMode_rsp_t;

void IPHI_GetHostFastRelockMode (IPHI_GetHostFastRelockMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetHostEgressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	polarity;
} IPHI_GetHostEgressLanePolarity_rsp_t;

void IPHI_GetHostEgressLanePolarity (IPHI_GetHostEgressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	polarity;
} IPHI_SetHostEgressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostEgressLanePolarity_rsp_t;

void IPHI_SetHostEgressLanePolarity (IPHI_SetHostEgressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetHostHistogram_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	histogram[256];
	uint16_t	slicer_levels[3];
} IPHI_GetHostHistogram_rsp_t;

void IPHI_GetHostHistogram (IPHI_GetHostHistogram_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_RelinkHostEgress_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_RelinkHostEgress_rsp_t;

void IPHI_RelinkHostEgress (IPHI_RelinkHostEgress_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetHostRxStatus_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	has_signal;
	uint8_t	is_clk_locked;
	uint8_t	cstune;
	uint8_t	rstune;
	uint8_t	term_att;
	uint16_t	vga_gain1;
	uint16_t	vga_gain2;
} IPHI_GetHostRxStatus_rsp_t;

void IPHI_GetHostRxStatus (IPHI_GetHostRxStatus_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetHostPulseResponse_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int32_t	rsp_val[19];
} IPHI_GetHostPulseResponse_rsp_t;

void IPHI_GetHostPulseResponse (IPHI_GetHostPulseResponse_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	fast_relock_mode;
} IPHI_SetHostFastRelockMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostFastRelockMode_rsp_t;

void IPHI_SetHostFastRelockMode (IPHI_SetHostFastRelockMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetHostIngressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	polarity;
} IPHI_GetHostIngressLanePolarity_rsp_t;

void IPHI_GetHostIngressLanePolarity (IPHI_GetHostIngressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	polarity;
} IPHI_SetHostIngressLanePolarity_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostIngressLanePolarity_rsp_t;

void IPHI_SetHostIngressLanePolarity (IPHI_SetHostIngressLanePolarity_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	mute;
} IPHI_SetHostIngressLaneMute_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostIngressLaneMute_rsp_t;

void IPHI_SetHostIngressLaneMute (IPHI_SetHostIngressLaneMute_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostIngressLaneMute_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mute;
} IPHI_GetHostIngressLaneMute_rsp_t;

void IPHI_GetHostIngressLaneMute (IPHI_GetHostIngressLaneMute_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
	int16_t	coefficients[3];
	uint16_t	low_eye;
	uint16_t	high_eye;
} IPHI_SetHostIngressFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostIngressFilterCoefficients_rsp_t;

void IPHI_SetHostIngressFilterCoefficients (IPHI_SetHostIngressFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetHostIngressFilterCoefficients_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	int16_t	coefficients[3];
	uint16_t	low_eye;
	uint16_t	high_eye;
} IPHI_GetHostIngressFilterCoefficients_rsp_t;

void IPHI_GetHostIngressFilterCoefficients (IPHI_GetHostIngressFilterCoefficients_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	msi_byte;
} IPHI_SetZrOhpMsiConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetZrOhpMsiConfig_rsp_t;

void IPHI_SetZrOhpMsiConfig (IPHI_SetZrOhpMsiConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetZrOhpMsiConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	msi_byte;
} IPHI_GetZrOhpMsiConfig_rsp_t;

void IPHI_GetZrOhpMsiConfig (IPHI_GetZrOhpMsiConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetZrOhpMsiAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	msi_byte;
} IPHI_GetZrOhpMsiAccepted_rsp_t;

void IPHI_GetZrOhpMsiAccepted (IPHI_GetZrOhpMsiAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetPcsMlgAlignmentMarkers_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	lane_marker;
} IPHI_GetPcsMlgAlignmentMarkers_rsp_t;

void IPHI_GetPcsMlgAlignmentMarkers (IPHI_GetPcsMlgAlignmentMarkers_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	lane_marker;
} IPHI_SetPcsMlgAlignmentMarkers_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPcsMlgAlignmentMarkers_rsp_t;

void IPHI_SetPcsMlgAlignmentMarkers (IPHI_SetPcsMlgAlignmentMarkers_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_SetOtnOhpSourceStat_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceStat_rsp_t;

void IPHI_SetOtnOhpSourceStat (IPHI_SetOtnOhpSourceStat_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint8_t	mode;
} IPHI_SetOtnOhpSourceBip8_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceBip8_rsp_t;

void IPHI_SetOtnOhpSourceBip8 (IPHI_SetOtnOhpSourceBip8_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_SetOtnOhpSourceBeiBiae_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceBeiBiae_rsp_t;

void IPHI_SetOtnOhpSourceBeiBiae (IPHI_SetOtnOhpSourceBeiBiae_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_SetOtnOhpSourceBdi_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceBdi_rsp_t;

void IPHI_SetOtnOhpSourceBdi (IPHI_SetOtnOhpSourceBdi_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint32_t	ftfl_mask[8];
} IPHI_SetOtnOhpSinkFtflAcceptedMask_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkFtflAcceptedMask_rsp_t;

void IPHI_SetOtnOhpSinkFtflAcceptedMask (IPHI_SetOtnOhpSinkFtflAcceptedMask_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSourceStat_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_GetOtnOhpSourceStat_rsp_t;

void IPHI_GetOtnOhpSourceStat (IPHI_GetOtnOhpSourceStat_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSourceBip8_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mode;
} IPHI_GetOtnOhpSourceBip8_rsp_t;

void IPHI_GetOtnOhpSourceBip8 (IPHI_GetOtnOhpSourceBip8_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSourceBeiBiae_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_GetOtnOhpSourceBeiBiae_rsp_t;

void IPHI_GetOtnOhpSourceBeiBiae (IPHI_GetOtnOhpSourceBeiBiae_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSourceBdi_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	mode;
	uint8_t	override_enable;
	uint8_t	override_value;
} IPHI_GetOtnOhpSourceBdi_rsp_t;

void IPHI_GetOtnOhpSourceBdi (IPHI_GetOtnOhpSourceBdi_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkFtflAcceptedMask_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	ftfl_mask[8];
} IPHI_GetOtnOhpSinkFtflAcceptedMask_rsp_t;

void IPHI_GetOtnOhpSinkFtflAcceptedMask (IPHI_GetOtnOhpSinkFtflAcceptedMask_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	payload_type_value;
	uint8_t	payload_type_enable;
} IPHI_SetOtnOhpSourcePt_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourcePt_rsp_t;

void IPHI_SetOtnOhpSourcePt (IPHI_SetOtnOhpSourcePt_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSourcePt_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	payload_type_value;
	uint8_t	payload_type_enable;
} IPHI_GetOtnOhpSourcePt_rsp_t;

void IPHI_GetOtnOhpSourcePt (IPHI_GetOtnOhpSourcePt_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint32_t	degraded_threshold;
	uint8_t	accum_good_seconds;
	uint8_t	accum_bad_seconds;
} IPHI_SetOtnOhpSinkDdegThreshold_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkDdegThreshold_rsp_t;

void IPHI_SetOtnOhpSinkDdegThreshold (IPHI_SetOtnOhpSinkDdegThreshold_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSinkDdegThreshold_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	degraded_threshold;
	uint8_t	accum_good_seconds;
	uint8_t	accum_bad_seconds;
} IPHI_GetOtnOhpSinkDdegThreshold_rsp_t;

void IPHI_GetOtnOhpSinkDdegThreshold (IPHI_GetOtnOhpSinkDdegThreshold_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	ftfl_value[256];
	uint8_t	ftfl_enable;
} IPHI_SetOtnOhpSourceFtfl_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceFtfl_rsp_t;

void IPHI_SetOtnOhpSourceFtfl (IPHI_SetOtnOhpSourceFtfl_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSourceFtfl_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	ftfl_value[256];
	uint8_t	ftfl_enable;
} IPHI_GetOtnOhpSourceFtfl_rsp_t;

void IPHI_GetOtnOhpSourceFtfl (IPHI_GetOtnOhpSourceFtfl_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level_reorder_array[8];
} IPHI_SetOtnOhpLayerReorder_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpLayerReorder_rsp_t;

void IPHI_SetOtnOhpLayerReorder (IPHI_SetOtnOhpLayerReorder_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpLayerReorder_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	layer_level_reorder_array[8];
} IPHI_GetOtnOhpLayerReorder_rsp_t;

void IPHI_GetOtnOhpLayerReorder (IPHI_GetOtnOhpLayerReorder_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
	uint8_t	layer_mode;
	uint8_t	tim_action_enable;
	uint8_t	ltc_action_enable;
} IPHI_SetOtnOhpSinkMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkMode_rsp_t;

void IPHI_SetOtnOhpSinkMode (IPHI_SetOtnOhpSinkMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	layer_level;
} IPHI_GetOtnOhpSinkMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	layer_mode;
	uint8_t	tim_action_enable;
	uint8_t	ltc_action_enable;
} IPHI_GetOtnOhpSinkMode_rsp_t;

void IPHI_GetOtnOhpSinkMode (IPHI_GetOtnOhpSinkMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	dm_subfield;
	uint8_t	dm_mode;
} IPHI_SetOtnOhpDmMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpDmMode_rsp_t;

void IPHI_SetOtnOhpDmMode (IPHI_SetOtnOhpDmMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	dm_subfield;
} IPHI_GetOtnOhpDmMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	dm_mode;
} IPHI_GetOtnOhpDmMode_rsp_t;

void IPHI_GetOtnOhpDmMode (IPHI_GetOtnOhpDmMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	dm_subfield;
	uint8_t	dm_action;
} IPHI_RunOtnOhpDm_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	dm_result;
	uint32_t	dm_measure;
} IPHI_RunOtnOhpDm_rsp_t;

void IPHI_RunOtnOhpDm (IPHI_RunOtnOhpDm_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
	uint32_t	phy_map_value[8];
	uint32_t	gid_value;
	uint8_t	pid_value;
	uint8_t	avail_value;
} IPHI_SetFlexOOhpSourceMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexOOhpSourceMode_rsp_t;

void IPHI_SetFlexOOhpSourceMode (IPHI_SetFlexOOhpSourceMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
} IPHI_GetFlexOOhpSourceMode_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	phy_map_value[8];
	uint32_t	gid_value;
	uint8_t	pid_value;
	uint8_t	avail_value;
} IPHI_GetFlexOOhpSourceMode_rsp_t;

void IPHI_GetFlexOOhpSourceMode (IPHI_GetFlexOOhpSourceMode_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
	uint32_t	phy_map_expected[8];
	uint32_t	gid_expected;
	uint8_t	pid_expected;
} IPHI_SetFlexOOhpSinkFieldsExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexOOhpSinkFieldsExpected_rsp_t;

void IPHI_SetFlexOOhpSinkFieldsExpected (IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
} IPHI_GetFlexOOhpSinkFieldsExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	phy_map_expected[8];
	uint32_t	gid_expected;
	uint8_t	pid_expected;
} IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t;

void IPHI_GetFlexOOhpSinkFieldsExpected (IPHI_GetFlexOOhpSinkFieldsExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	phy_map_expected[32];
	uint32_t	gid_expected;
	uint8_t	pid_expected;
} IPHI_SetFlexEOhpSinkFieldsExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexEOhpSinkFieldsExpected_rsp_t;

void IPHI_SetFlexEOhpSinkFieldsExpected (IPHI_SetFlexEOhpSinkFieldsExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetFlexEOhpSinkFieldsExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	phy_map_expected[32];
	uint32_t	gid_expected;
	uint8_t	pid_expected;
} IPHI_GetFlexEOhpSinkFieldsExpected_rsp_t;

void IPHI_GetFlexEOhpSinkFieldsExpected (IPHI_GetFlexEOhpSinkFieldsExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetFlexEOhpSinkFieldsAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	phy_map_accepted[32];
	uint32_t	gid_accepted;
	uint8_t	pid_accepted;
	uint8_t	rpf_accepted;
} IPHI_GetFlexEOhpSinkFieldsAccepted_rsp_t;

void IPHI_GetFlexEOhpSinkFieldsAccepted (IPHI_GetFlexEOhpSinkFieldsAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	aps_channel_select;
	uint32_t	aps_value;
	uint8_t	aps_enable;
} IPHI_SetOtnOhpSourceApsChannels_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceApsChannels_rsp_t;

void IPHI_SetOtnOhpSourceApsChannels (IPHI_SetOtnOhpSourceApsChannels_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	aps_channel_select;
} IPHI_GetOtnOhpSourceApsChannels_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	aps_value;
	uint8_t	aps_enable;
} IPHI_GetOtnOhpSourceApsChannels_rsp_t;

void IPHI_GetOtnOhpSourceApsChannels (IPHI_GetOtnOhpSourceApsChannels_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	field_level;
	uint8_t	map_level;
	uint8_t	tti_sapi[16];
	uint8_t	tti_dapi[16];
	uint8_t	tti_os[32];
	uint8_t	enable;
} IPHI_SetOtnOhpSourceTti_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceTti_rsp_t;

void IPHI_SetOtnOhpSourceTti (IPHI_SetOtnOhpSourceTti_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	field_level;
	uint8_t	map_level;
} IPHI_GetOtnOhpSourceTti_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	tti_sapi[16];
	uint8_t	tti_dapi[16];
	uint8_t	tti_os[32];
	uint8_t	enable;
} IPHI_GetOtnOhpSourceTti_rsp_t;

void IPHI_GetOtnOhpSourceTti (IPHI_GetOtnOhpSourceTti_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	field_level;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkTtiAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	tti_sapi_accepted[16];
	uint8_t	tti_dapi_accepted[16];
	uint8_t	tti_os_accepted[32];
} IPHI_GetOtnOhpSinkTtiAccepted_rsp_t;

void IPHI_GetOtnOhpSinkTtiAccepted (IPHI_GetOtnOhpSinkTtiAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	field_level;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkTtiExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	tti_sapi_expected[16];
	uint8_t	tti_dapi_expected[16];
	uint8_t	tti_os_expected[32];
	uint16_t	tti_sapi_expected_mask;
	uint16_t	tti_dapi_expected_mask;
	uint32_t	tti_os_expected_mask;
} IPHI_GetOtnOhpSinkTtiExpected_rsp_t;

void IPHI_GetOtnOhpSinkTtiExpected (IPHI_GetOtnOhpSinkTtiExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	field_level;
	uint8_t	map_level;
	uint8_t	tti_sapi_expected[16];
	uint8_t	tti_dapi_expected[16];
	uint8_t	tti_os_expected[32];
	uint16_t	tti_sapi_expected_mask;
	uint16_t	tti_dapi_expected_mask;
	uint32_t	tti_os_expected_mask;
} IPHI_SetOtnOhpSinkTtiExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkTtiExpected_rsp_t;

void IPHI_SetOtnOhpSinkTtiExpected (IPHI_SetOtnOhpSinkTtiExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkPtExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	payload_type_expected;
} IPHI_GetOtnOhpSinkPtExpected_rsp_t;

void IPHI_GetOtnOhpSinkPtExpected (IPHI_GetOtnOhpSinkPtExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	payload_type_expected;
} IPHI_SetOtnOhpSinkPtExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkPtExpected_rsp_t;

void IPHI_SetOtnOhpSinkPtExpected (IPHI_SetOtnOhpSinkPtExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkPtAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	payload_type_accepted;
} IPHI_GetOtnOhpSinkPtAccepted_rsp_t;

void IPHI_GetOtnOhpSinkPtAccepted (IPHI_GetOtnOhpSinkPtAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	aps_channel_select;
} IPHI_GetOtnOhpSinkApsChannels_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	aps_value;
} IPHI_GetOtnOhpSinkApsChannels_rsp_t;

void IPHI_GetOtnOhpSinkApsChannels (IPHI_GetOtnOhpSinkApsChannels_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	msi_expected[80];
	uint8_t	msi_expected_mask[10];
} IPHI_SetOtnOhpSinkMsiExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSinkMsiExpected_rsp_t;

void IPHI_SetOtnOhpSinkMsiExpected (IPHI_SetOtnOhpSinkMsiExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkMsiExpected_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	msi_expected[80];
	uint8_t	msi_expected_mask[10];
} IPHI_GetOtnOhpSinkMsiExpected_rsp_t;

void IPHI_GetOtnOhpSinkMsiExpected (IPHI_GetOtnOhpSinkMsiExpected_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkMsiAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	msi_accepted[80];
} IPHI_GetOtnOhpSinkMsiAccepted_rsp_t;

void IPHI_GetOtnOhpSinkMsiAccepted (IPHI_GetOtnOhpSinkMsiAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	msi_value[80];
	uint8_t	msi_enable;
} IPHI_SetOtnOhpSourceMsi_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceMsi_rsp_t;

void IPHI_SetOtnOhpSourceMsi (IPHI_SetOtnOhpSourceMsi_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSourceMsi_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	msi_value[80];
	uint8_t	msi_enable;
} IPHI_GetOtnOhpSourceMsi_rsp_t;

void IPHI_GetOtnOhpSourceMsi (IPHI_GetOtnOhpSourceMsi_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	csf_mode;
	uint8_t	csf_override_value;
	uint8_t	csf_override_enable;
} IPHI_SetOtnOhpSourceCsf_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhpSourceCsf_rsp_t;

void IPHI_SetOtnOhpSourceCsf (IPHI_SetOtnOhpSourceCsf_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSourceCsf_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	csf_mode;
	uint8_t	csf_override_value;
	uint8_t	csf_override_enable;
} IPHI_GetOtnOhpSourceCsf_rsp_t;

void IPHI_GetOtnOhpSourceCsf (IPHI_GetOtnOhpSourceCsf_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpSinkFtflAccepted_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	ftfl_accepted[256];
} IPHI_GetOtnOhpSinkFtflAccepted_rsp_t;

void IPHI_GetOtnOhpSinkFtflAccepted (IPHI_GetOtnOhpSinkFtflAccepted_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint16_t	data[176];
} IPHI_LoadOhaFw_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_LoadOhaFw_rsp_t;

void IPHI_LoadOhaFw (IPHI_LoadOhaFw_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetOhaFw_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	srm_fw_ready;
} IPHI_GetOhaFw_rsp_t;

void IPHI_GetOhaFw (IPHI_GetOhaFw_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	action;
} IPHI_SetOhaFw_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOhaFw_rsp_t;

void IPHI_SetOhaFw (IPHI_SetOhaFw_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetOhaFwVersion_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	fw_version;
} IPHI_GetOhaFwVersion_rsp_t;

void IPHI_GetOhaFwVersion (IPHI_GetOhaFwVersion_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	sgmii_channel;
	uint8_t	sgmii_rate;
	uint8_t	lpbk_mode;
	uint8_t	rx_discard_on_address_mismatch;
	uint64_t	tx_mac_src_address;
	uint64_t	tx_mac_dst_address;
} IPHI_SetOhaGlobalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOhaGlobalConfig_rsp_t;

void IPHI_SetOhaGlobalConfig (IPHI_SetOhaGlobalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	sgmii_channel;
} IPHI_GetOhaGlobalConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	sgmii_rate;
	uint8_t	lpbk_mode;
	uint8_t	rx_discard_on_address_mismatch;
	uint64_t	tx_mac_src_address;
	uint64_t	tx_mac_dst_address;
} IPHI_GetOhaGlobalConfig_rsp_t;

void IPHI_GetOhaGlobalConfig (IPHI_GetOhaGlobalConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	sgmii_channel;
} IPHI_GetOhaGlobalStatus_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	ether_stats_pkts;
	uint32_t	ether_stats_octets;
	uint32_t	ether_stats_crcalignerrors;
	uint8_t	pcs_link;
} IPHI_GetOhaGlobalStatus_rsp_t;

void IPHI_GetOhaGlobalStatus (IPHI_GetOhaGlobalStatus_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
	uint8_t	sgmii_channel;
	uint8_t	add_byte_select[64];
	uint8_t	add_byte_mask[64];
	uint8_t	add_mfas_align;
	uint8_t	drop_byte_select[64];
	uint8_t	drop_ohbu_length;
	uint8_t	port_enable;
} IPHI_SetOtnOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtnOhaConfig_rsp_t;

void IPHI_SetOtnOhaConfig (IPHI_SetOtnOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	sgmii_channel;
	uint8_t	add_byte_select[64];
	uint8_t	add_byte_mask[64];
	uint8_t	add_mfas_align;
	uint8_t	drop_byte_select[64];
	uint8_t	drop_ohbu_length;
	uint8_t	port_enable;
} IPHI_GetOtnOhaConfig_rsp_t;

void IPHI_GetOtnOhaConfig (IPHI_GetOtnOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	sgmii_channel;
	uint8_t	drop_ohbu_length;
	uint8_t	add_pcs_mask;
	uint8_t	port_enable;
} IPHI_SetFlexeOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexeOhaConfig_rsp_t;

void IPHI_SetFlexeOhaConfig (IPHI_SetFlexeOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetFlexeOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	sgmii_channel;
	uint8_t	drop_ohbu_length;
	uint8_t	add_pcs_mask;
	uint8_t	port_enable;
} IPHI_GetFlexeOhaConfig_rsp_t;

void IPHI_GetFlexeOhaConfig (IPHI_GetFlexeOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	config_target;
	uint8_t	sgmii_channel;
	uint8_t	add_byte_select[40];
	uint8_t	add_byte_mask[40];
	uint8_t	drop_byte_select[40];
	uint8_t	drop_ohbu_length;
	uint8_t	mfas_insertion_enable;
	uint8_t	port_enable;
} IPHI_SetFlexoOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetFlexoOhaConfig_rsp_t;

void IPHI_SetFlexoOhaConfig (IPHI_SetFlexoOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	config_target;
} IPHI_GetFlexoOhaConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	sgmii_channel;
	uint8_t	add_byte_select[40];
	uint8_t	add_byte_mask[40];
	uint8_t	drop_byte_select[40];
	uint8_t	drop_ohbu_length;
	uint8_t	mfas_insertion_enable;
	uint8_t	port_enable;
} IPHI_GetFlexoOhaConfig_rsp_t;

void IPHI_GetFlexoOhaConfig (IPHI_GetFlexoOhaConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreOfecTestPatternCheckerStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_bit_count;
	uint64_t	accum_error_count;
	uint64_t	max_bit_count;
	uint64_t	max_error_count;
	uint64_t	min_bit_count;
	uint64_t	min_error_count;
	uint64_t	instant_bit_count;
	uint64_t	instant_error_count;
} IPHI_GetCoreOfecTestPatternCheckerStatistics_rsp_t;

void IPHI_GetCoreOfecTestPatternCheckerStatistics (IPHI_GetCoreOfecTestPatternCheckerStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreOfecTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetCoreOfecTestPatternCheckerConfig_rsp_t;

void IPHI_GetCoreOfecTestPatternCheckerConfig (IPHI_GetCoreOfecTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreOfecTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetCoreOfecTestPatternGeneratorConfig_rsp_t;

void IPHI_GetCoreOfecTestPatternGeneratorConfig (IPHI_GetCoreOfecTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetCoreOfecTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetCoreOfecTestPatternCheckerConfig_rsp_t;

void IPHI_SetCoreOfecTestPatternCheckerConfig (IPHI_SetCoreOfecTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetCoreOfecTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetCoreOfecTestPatternGeneratorConfig_rsp_t;

void IPHI_SetCoreOfecTestPatternGeneratorConfig (IPHI_SetCoreOfecTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineOfecFramedTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type[4];
	uint8_t	enable;
} IPHI_GetLineOfecFramedTestPatternCheckerConfig_rsp_t;

void IPHI_GetLineOfecFramedTestPatternCheckerConfig (IPHI_GetLineOfecFramedTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineOfecFramedTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type[4];
	uint32_t	prbs_seed[4];
	uint8_t	enable;
} IPHI_GetLineOfecFramedTestPatternGeneratorConfig_rsp_t;

void IPHI_GetLineOfecFramedTestPatternGeneratorConfig (IPHI_GetLineOfecFramedTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetLineOfecFramedTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineOfecFramedTestPatternCheckerConfig_rsp_t;

void IPHI_SetLineOfecFramedTestPatternCheckerConfig (IPHI_SetLineOfecFramedTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint32_t	prbs_seed;
	uint8_t	enable;
} IPHI_SetLineOfecFramedTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetLineOfecFramedTestPatternGeneratorConfig_rsp_t;

void IPHI_SetLineOfecFramedTestPatternGeneratorConfig (IPHI_SetLineOfecFramedTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_bit_count;
	uint64_t	accum_error_count;
	uint64_t	max_bit_count;
	uint64_t	max_error_count;
	uint64_t	min_bit_count;
	uint64_t	min_error_count;
	uint64_t	instant_bit_count;
	uint64_t	instant_error_count;
} IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t;

void IPHI_GetCoreCfecTestPatternCheckerStatistics (IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	pcs_signal_type;
	uint8_t	enable;
} IPHI_SetPcsTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPcsTestPatternGeneratorConfig_rsp_t;

void IPHI_SetPcsTestPatternGeneratorConfig (IPHI_SetPcsTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetPcsTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	pcs_signal_type;
	uint8_t	enable;
} IPHI_GetPcsTestPatternGeneratorConfig_rsp_t;

void IPHI_GetPcsTestPatternGeneratorConfig (IPHI_GetPcsTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	pcs_signal_type;
	uint8_t	enable;
} IPHI_SetPcsTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetPcsTestPatternCheckerConfig_rsp_t;

void IPHI_SetPcsTestPatternCheckerConfig (IPHI_SetPcsTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetPcsTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	pcs_signal_type;
	uint8_t	enable;
} IPHI_GetPcsTestPatternCheckerConfig_rsp_t;

void IPHI_GetPcsTestPatternCheckerConfig (IPHI_GetPcsTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetPcsTestPatternCheckerStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_bit_count;
	uint64_t	accum_error_count;
	uint64_t	max_bit_count;
	uint64_t	max_error_count;
	uint64_t	min_bit_count;
	uint64_t	min_error_count;
	uint64_t	instant_bit_count;
	uint64_t	instant_error_count;
} IPHI_GetPcsTestPatternCheckerStatistics_rsp_t;

void IPHI_GetPcsTestPatternCheckerStatistics (IPHI_GetPcsTestPatternCheckerStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetCoreCfecTestPatternCheckerConfig_rsp_t;

void IPHI_SetCoreCfecTestPatternCheckerConfig (IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetCoreCfecTestPatternGeneratorConfig_rsp_t;

void IPHI_SetCoreCfecTestPatternGeneratorConfig (IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreCfecTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetCoreCfecTestPatternCheckerConfig_rsp_t;

void IPHI_GetCoreCfecTestPatternCheckerConfig (IPHI_GetCoreCfecTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetCoreCfecTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetCoreCfecTestPatternGeneratorConfig_rsp_t;

void IPHI_GetCoreCfecTestPatternGeneratorConfig (IPHI_GetCoreCfecTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	prbs_type_1;
	uint8_t	prbs_type_2;
	uint8_t	enable;
} IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostUnframedTestPatternGeneratorConfig_rsp_t;

void IPHI_SetHostUnframedTestPatternGeneratorConfig (IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	prbs_type_1;
	uint8_t	prbs_type_2;
	uint8_t	enable;
} IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t;

void IPHI_GetHostUnframedTestPatternGeneratorConfig (IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	prbs_type_1;
	uint8_t	prbs_type_2;
	uint8_t	enable;
} IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostUnframedTestPatternCheckerConfig_rsp_t;

void IPHI_SetHostUnframedTestPatternCheckerConfig (IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	prbs_type_1;
	uint8_t	prbs_type_2;
	uint8_t	enable;
} IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t;

void IPHI_GetHostUnframedTestPatternCheckerConfig (IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtuServerTestPatternGeneratorConfig_rsp_t;

void IPHI_SetOtuServerTestPatternGeneratorConfig (IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetOtuServerTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtuServerTestPatternCheckerConfig_rsp_t;

void IPHI_SetOtuServerTestPatternCheckerConfig (IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t;

void IPHI_GetOtuServerTestPatternGeneratorConfig (IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetOtuServerTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t;

void IPHI_GetOtuServerTestPatternCheckerConfig (IPHI_GetOtuServerTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	signal_type;
	uint8_t	keep_incoming_fs;
	uint8_t	enable;
} IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtuClientTestPatternGeneratorConfig_rsp_t;

void IPHI_SetOtuClientTestPatternGeneratorConfig (IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_SetOtuClientTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetOtuClientTestPatternCheckerConfig_rsp_t;

void IPHI_SetOtuClientTestPatternCheckerConfig (IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
	uint8_t	keep_incoming_fs;
} IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t;

void IPHI_GetOtuClientTestPatternGeneratorConfig (IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetOtuClientTestPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	signal_type;
	uint8_t	enable;
} IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t;

void IPHI_GetOtuClientTestPatternCheckerConfig (IPHI_GetOtuClientTestPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetOtuTestPatternCheckerStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_prbs_bit_count;
	uint64_t	accum_prbs_error_count;
	uint64_t	max_prbs_bit_count;
	uint64_t	max_prbs_error_count;
	uint64_t	min_prbs_bit_count;
	uint64_t	min_prbs_error_count;
	uint64_t	instant_prbs_bit_count;
	uint64_t	instant_prbs_error_count;
} IPHI_GetOtuTestPatternCheckerStatistics_rsp_t;

void IPHI_GetOtuTestPatternCheckerStatistics (IPHI_GetOtuTestPatternCheckerStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	standard_type_1;
	uint8_t	standard_type_2;
	uint8_t	enable;
} IPHI_SetHostUnframedStandardPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostUnframedStandardPatternGeneratorConfig_rsp_t;

void IPHI_SetHostUnframedStandardPatternGeneratorConfig (IPHI_SetHostUnframedStandardPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostUnframedStandardPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	standard_type_1;
	uint8_t	standard_type_2;
	uint8_t	enable;
} IPHI_GetHostUnframedStandardPatternGeneratorConfig_rsp_t;

void IPHI_GetHostUnframedStandardPatternGeneratorConfig (IPHI_GetHostUnframedStandardPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	fixed_pattern_1[8];
	uint8_t	fixed_pattern_2[8];
	uint8_t	enable;
} IPHI_SetHostUnframedCustomPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostUnframedCustomPatternGeneratorConfig_rsp_t;

void IPHI_SetHostUnframedCustomPatternGeneratorConfig (IPHI_SetHostUnframedCustomPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostUnframedCustomPatternGeneratorConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	fixed_pattern_1[8];
	uint8_t	fixed_pattern_2[8];
	uint8_t	enable;
} IPHI_GetHostUnframedCustomPatternGeneratorConfig_rsp_t;

void IPHI_GetHostUnframedCustomPatternGeneratorConfig (IPHI_GetHostUnframedCustomPatternGeneratorConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
	uint8_t	fixed_pattern_1[8];
	uint8_t	fixed_pattern_2[8];
	uint8_t	enable;
} IPHI_SetHostUnframedCustomPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetHostUnframedCustomPatternCheckerConfig_rsp_t;

void IPHI_SetHostUnframedCustomPatternCheckerConfig (IPHI_SetHostUnframedCustomPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	dual;
} IPHI_GetHostUnframedCustomPatternCheckerConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	fixed_pattern_1[8];
	uint8_t	fixed_pattern_2[8];
	uint8_t	enable;
} IPHI_GetHostUnframedCustomPatternCheckerConfig_rsp_t;

void IPHI_GetHostUnframedCustomPatternCheckerConfig (IPHI_GetHostUnframedCustomPatternCheckerConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	bit_count;
	uint32_t	error_count;
	uint8_t	sync_status;
	uint8_t	saturated;
} IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t;

void IPHI_GetHostUnframedTestPatternCheckerStatistics (IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetIngressSmInformation_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	up_time;
	uint8_t	state;
	uint8_t	debug_field_1;
	uint8_t	debug_field_2;
	uint8_t	debug_field_3;
	uint8_t	debug_field_4;
	uint8_t	debug_field_5;
	uint8_t	debug_field_6;
	uint8_t	debug_field_7;
	uint32_t	debug_field_8;
	uint32_t	debug_field_9;
	uint32_t	debug_field_10;
	uint32_t	debug_field_11;
	uint32_t	debug_field_12;
	uint32_t	debug_field_13;
	uint16_t	dsp_mse_hi;
	uint16_t	dsp_mse_hq;
	uint16_t	dsp_mse_vi;
	uint16_t	dsp_mse_vq;
	uint16_t	agc_gain_hi;
	uint16_t	agc_gain_hq;
	uint16_t	agc_gain_vi;
	uint16_t	agc_gain_vq;
} IPHI_GetIngressSmInformation_rsp_t;

void IPHI_GetIngressSmInformation (IPHI_GetIngressSmInformation_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetFawErrorStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_fas_bit_count;
	uint64_t	accum_fas_error_count;
	uint64_t	max_fas_bit_count;
	uint64_t	max_fas_error_count;
	uint64_t	min_fas_bit_count;
	uint64_t	min_fas_error_count;
	uint64_t	instant_fas_bit_count;
	uint64_t	instant_fas_error_count;
} IPHI_GetFawErrorStatistics_rsp_t;

void IPHI_GetFawErrorStatistics (IPHI_GetFawErrorStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetErrorCorrectionStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_bit_count;
	uint64_t	accum_corrected_error_count;
	uint64_t	accum_uncorrected_codeword_count;
	uint64_t	accum_codeword_count;
	uint64_t	max_corrected_bit_count;
	uint64_t	max_corrected_error_count;
	uint64_t	max_uncorrected_codeword_count;
	uint64_t	max_codeword_count;
	uint64_t	min_corrected_bit_count;
	uint64_t	min_corrected_error_count;
	uint64_t	min_uncorrected_codeword_count;
	uint64_t	min_codeword_count;
	uint64_t	instant_corrected_bit_count;
	uint64_t	instant_corrected_error_count;
	uint64_t	instant_uncorrected_codeword_count;
	uint64_t	instant_codeword_count;
} IPHI_GetErrorCorrectionStatistics_rsp_t;

void IPHI_GetErrorCorrectionStatistics (IPHI_GetErrorCorrectionStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetPcsErrorStatistics_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	accum_bip8_count;
	uint64_t	accum_bip8_error_count;
	uint64_t	accum_sh_count;
	uint64_t	accum_sh_error_count;
	uint64_t	max_bip8_count;
	uint64_t	max_bip8_error_count;
	uint64_t	max_sh_count;
	uint64_t	max_sh_error_count;
	uint64_t	min_bip8_count;
	uint64_t	min_bip8_error_count;
	uint64_t	min_sh_count;
	uint64_t	min_sh_error_count;
	uint64_t	instant_bip8_count;
	uint64_t	instant_bip8_error_count;
	uint64_t	instant_sh_count;
	uint64_t	instant_sh_error_count;
} IPHI_GetPcsErrorStatistics_rsp_t;

void IPHI_GetPcsErrorStatistics (IPHI_GetPcsErrorStatistics_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetFawErrorStatisticsOccurrenceInfo_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	occurrence_max_fas_count;
	uint16_t	occurrence_min_fas_count;
} IPHI_GetFawErrorStatisticsOccurrenceInfo_rsp_t;

void IPHI_GetFawErrorStatisticsOccurrenceInfo (IPHI_GetFawErrorStatisticsOccurrenceInfo_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetPcsErrorStatisticsOccurrenceInfo_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	occurrence_max_bip8_count;
	uint16_t	occurrence_min_bip8_count;
	uint16_t	occurrence_max_sh_count;
	uint16_t	occurrence_min_sh_count;
} IPHI_GetPcsErrorStatisticsOccurrenceInfo_rsp_t;

void IPHI_GetPcsErrorStatisticsOccurrenceInfo (IPHI_GetPcsErrorStatisticsOccurrenceInfo_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	occurrence_max_bit_count;
	uint16_t	occurrence_min_bit_count;
	uint16_t	occurrence_max_codeword_count;
	uint16_t	occurrence_min_codeword_count;
} IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_rsp_t;

void IPHI_GetErrorCorrectionStatisticsOccurrenceInfo (IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetEthernetIdleTrafficTimer_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	timer_value;
} IPHI_GetEthernetIdleTrafficTimer_rsp_t;

void IPHI_GetEthernetIdleTrafficTimer (IPHI_GetEthernetIdleTrafficTimer_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint16_t	timer_value;
} IPHI_SetEthernetIdleTrafficTimer_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetIdleTrafficTimer_rsp_t;

void IPHI_SetEthernetIdleTrafficTimer (IPHI_SetEthernetIdleTrafficTimer_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetEthernetBjAmConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	four_lane_pmd;
} IPHI_GetEthernetBjAmConfig_rsp_t;

void IPHI_GetEthernetBjAmConfig (IPHI_GetEthernetBjAmConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	four_lane_pmd;
} IPHI_SetEthernetBjAmConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetBjAmConfig_rsp_t;

void IPHI_SetEthernetBjAmConfig (IPHI_SetEthernetBjAmConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint16_t	max_packet_length;
	uint16_t	max_broad_multi_length;
	uint16_t	max_jabber_length;
} IPHI_SetEthernetMaxFrameLength_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetMaxFrameLength_rsp_t;

void IPHI_SetEthernetMaxFrameLength (IPHI_SetEthernetMaxFrameLength_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEthernetMaxFrameLength_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	max_packet_length;
	uint16_t	max_broad_multi_length;
	uint16_t	max_jabber_length;
} IPHI_GetEthernetMaxFrameLength_rsp_t;

void IPHI_GetEthernetMaxFrameLength (IPHI_GetEthernetMaxFrameLength_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEthernetCounters_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	ether_stats_undersize_pkts;
	uint64_t	ether_stats_pkts_64_octets;
	uint64_t	ether_stats_pkts_65_to_127_octets;
	uint64_t	ether_stats_pkts_128_to_255_octets;
	uint64_t	ether_stats_pkts_256_to_511_octets;
	uint64_t	ether_stats_pkts_512_to_1023_octets;
	uint64_t	ether_stats_pkts_1024_to_1518_octets;
	uint64_t	ether_stats_pkts_1519_to_max_octets;
	uint64_t	ether_stats_oversize_pkts;
	uint64_t	ether_stats_pkts;
	uint64_t	ether_stats_octets;
	uint64_t	ether_stats_broadcast_pkts;
	uint64_t	ether_stats_multicast_pkts;
	uint64_t	ether_stats_jabbers;
	uint64_t	ether_stats_fragments;
	uint64_t	ether_stats_crcalignerrors;
	uint64_t	ether_stats_packet_trap;
} IPHI_GetEthernetCounters_rsp_t;

void IPHI_GetEthernetCounters (IPHI_GetEthernetCounters_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint8_t	clean_memory;
} IPHI_ReadEthernetPacketTrap_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	frame_size;
	uint16_t	remaining_bytes;
	uint8_t	data[256];
} IPHI_ReadEthernetPacketTrap_rsp_t;

void IPHI_ReadEthernetPacketTrap (IPHI_ReadEthernetPacketTrap_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEthernetPacketTrapConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint64_t	mac_source_address;
	uint64_t	mac_source_address_mask;
	uint64_t	mac_destination_address;
	uint64_t	mac_destination_address_mask;
	uint16_t	mac_ethertype;
	uint16_t	mac_ethertype_mask;
} IPHI_GetEthernetPacketTrapConfig_rsp_t;

void IPHI_GetEthernetPacketTrapConfig (IPHI_GetEthernetPacketTrapConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
	uint64_t	mac_source_address;
	uint64_t	mac_source_address_mask;
	uint64_t	mac_destination_address;
	uint64_t	mac_destination_address_mask;
	uint16_t	mac_ethertype;
	uint16_t	mac_ethertype_mask;
} IPHI_SetEthernetPacketTrapConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetEthernetPacketTrapConfig_rsp_t;

void IPHI_SetEthernetPacketTrapConfig (IPHI_SetEthernetPacketTrapConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	map_level;
} IPHI_GetOtnOhpAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	ddeg_bus;
	uint8_t	dtim_bus;
	uint8_t	diae_bus;
	uint8_t	dbiae_bus;
	uint8_t	dbdi_bus;
	uint8_t	dltc_bus;
	uint8_t	dais_bus;
	uint8_t	doci_bus;
	uint8_t	dlck_bus;
	uint8_t	dmsim;
	uint8_t	dplm;
	uint8_t	dcsf;
} IPHI_GetOtnOhpAlarms_rsp_t;

void IPHI_GetOtnOhpAlarms (IPHI_GetOtnOhpAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetOtnAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	otu_dloflane_bus;
	uint8_t	otu_dlol;
	uint8_t	otu_dlof;
	uint8_t	otu_dlom;
} IPHI_GetOtnAlarms_rsp_t;

void IPHI_GetOtnAlarms (IPHI_GetOtnAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
} IPHI_GetOtnGmpAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	odu_map1_dloflom;
	uint8_t	odu_map2_dloflom;
	uint8_t	gmp_host_dloomfi;
	uint8_t	gmp_map1_dloomfi;
	uint8_t	gmp_map2_dloomfi;
} IPHI_GetOtnGmpAlarms_rsp_t;

void IPHI_GetOtnGmpAlarms (IPHI_GetOtnGmpAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetEthernetAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	pcs_align_status_n;
	uint8_t	pcs_lf_detected;
	uint8_t	pcs_rf_detected;
	uint8_t	pcs_hi_ber;
	uint8_t	pcs_hi_ser;
	uint8_t	pcs_dLRC;
	uint8_t	pcs257_am_lock_n;
	uint32_t	pcs66_block_lock_n;
	uint32_t	pcs66_am_lock_n;
} IPHI_GetEthernetAlarms_rsp_t;

void IPHI_GetEthernetAlarms (IPHI_GetEthernetAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	direction;
	uint8_t	channel;
} IPHI_GetFlexOAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	flexo_dlol;
	uint8_t	flexo_dlom;
	uint8_t	flexo_dloflom;
	uint8_t	flexo_drdi;
	uint8_t	flexo_dgidm;
	uint8_t	flexo_dpmm;
} IPHI_GetFlexOAlarms_rsp_t;

void IPHI_GetFlexOAlarms (IPHI_GetFlexOAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	channel;
	uint8_t	direction;
} IPHI_GetFlexEAlarms_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	flexe_drdi;
	uint8_t	flexe_dgidm;
	uint8_t	flexe_dpmm;
	uint8_t	flexe_dlof;
	uint8_t	flexe_dlom;
} IPHI_GetFlexEAlarms_rsp_t;

void IPHI_GetFlexEAlarms (IPHI_GetFlexEAlarms_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	sensor_id_0;
	uint8_t	sensor_id_1;
	uint8_t	sensor_id_2;
	uint8_t	sensor_id_3;
} IPHI_GetTemperature_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint32_t	temperature_id_0;
	uint32_t	temperature_id_1;
	uint32_t	temperature_id_2;
	uint32_t	temperature_id_3;
} IPHI_GetTemperature_rsp_t;

void IPHI_GetTemperature (IPHI_GetTemperature_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	lane;
} IPHI_ReadLinePowerSupply_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	rx_vdda[6];
	uint16_t	rx_vssa[10];
	uint16_t	rx_net1[12];
	uint16_t	rx_net2[12];
	uint16_t	rx_net3[12];
	uint16_t	rx_net4[12];
	uint16_t	tx_vdda_h;
	uint16_t	tx_vddd_h;
	uint16_t	tx_vdda_v;
	uint16_t	tx_vddd_v;
	uint16_t	tx_net1[12];
	uint16_t	tx_net2[12];
} IPHI_ReadLinePowerSupply_rsp_t;

void IPHI_ReadLinePowerSupply (IPHI_ReadLinePowerSupply_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_ReleaseDiagnosticUnit_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_ReleaseDiagnosticUnit_rsp_t;

void IPHI_ReleaseDiagnosticUnit (IPHI_ReleaseDiagnosticUnit_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	load_new_capture;
} IPHI_GetDuFcrCapture_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	data[320];
	uint16_t	remaining_calls;
} IPHI_GetDuFcrCapture_rsp_t;

void IPHI_GetDuFcrCapture (IPHI_GetDuFcrCapture_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	load_new_capture;
} IPHI_GetDuAdcCapture_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	data[480];
	uint16_t	remaining_calls;
} IPHI_GetDuAdcCapture_rsp_t;

void IPHI_GetDuAdcCapture (IPHI_GetDuAdcCapture_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	occurrence_max_q;
	uint16_t	occurrence_min_q;
	uint16_t	occurrence_max_cd;
	uint16_t	occurrence_min_cd;
	uint16_t	occurrence_max_dgd;
	uint16_t	occurrence_min_dgd;
	uint16_t	reserved_0;
	uint16_t	reserved_1;
	uint16_t	occurrence_max_pdl;
	uint16_t	occurrence_min_pdl;
	uint16_t	occurrence_max_osnr;
	uint16_t	occurrence_min_osnr;
	uint16_t	occurrence_max_esnr;
	uint16_t	occurrence_min_esnr;
	uint16_t	occurrence_max_cfo;
	uint16_t	occurrence_min_cfo;
	uint16_t	occurrence_max_evm;
	uint16_t	occurrence_min_evm;
	uint16_t	occurrence_max_sop;
	uint16_t	occurrence_min_sop;
	uint16_t	reserved_2;
	uint16_t	reserved_3;
	uint16_t	occurrence_max_rx_angle_h;
	uint16_t	occurrence_min_rx_angle_h;
	uint16_t	occurrence_max_rx_angle_v;
	uint16_t	occurrence_min_rx_angle_v;
	uint16_t	occurrence_max_rx_gain_mism_h;
	uint16_t	occurrence_min_rx_gain_mism_h;
	uint16_t	occurrence_max_rx_gain_mism_v;
	uint16_t	occurrence_min_rx_gain_mism_v;
	uint16_t	occurrence_max_rx_skew_h;
	uint16_t	occurrence_min_rx_skew_h;
	uint16_t	occurrence_max_rx_skew_v;
	uint16_t	occurrence_min_rx_skew_v;
	uint16_t	occurrence_max_rx_dc_h;
	uint16_t	occurrence_min_rx_dc_h;
	uint16_t	occurrence_max_rx_dc_v;
	uint16_t	occurrence_min_rx_dc_v;
	uint16_t	occurrence_max_tx_angle_h;
	uint16_t	occurrence_min_tx_angle_h;
	uint16_t	occurrence_max_tx_angle_v;
	uint16_t	occurrence_min_tx_angle_v;
	uint16_t	occurrence_max_tx_gain_mism_h;
	uint16_t	occurrence_min_tx_gain_mism_h;
	uint16_t	occurrence_max_tx_gain_mism_v;
	uint16_t	occurrence_min_tx_gain_mism_v;
	uint16_t	occurrence_max_tx_skew_h;
	uint16_t	occurrence_min_tx_skew_h;
	uint16_t	occurrence_max_tx_skew_v;
	uint16_t	occurrence_min_tx_skew_v;
	uint16_t	occurrence_max_rx_csr_h;
	uint16_t	occurrence_min_rx_csr_h;
	uint16_t	occurrence_max_rx_csr_v;
	uint16_t	occurrence_min_rx_csr_v;
} IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_rsp_t;

void IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo (IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	action;
	uint8_t	lut;
	uint16_t	arg_array[32];
} IPHI_SetOpticalMonitorsConfig_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	done_ok;
} IPHI_SetOpticalMonitorsConfig_rsp_t;

void IPHI_SetOpticalMonitorsConfig (IPHI_SetOpticalMonitorsConfig_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetLineOpticalChannelMonitorsAll_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	q_average;
	uint16_t	q_min;
	uint16_t	q_max;
	int16_t	cd_average;
	int16_t	cd_min;
	int16_t	cd_max;
	uint16_t	dgd_average;
	uint16_t	dgd_min;
	uint16_t	dgd_max;
	uint16_t	reserved_0;
	uint16_t	reserved_1;
	uint16_t	reserved_2;
	uint16_t	pdl_average;
	uint16_t	pdl_min;
	uint16_t	pdl_max;
	uint16_t	osnr_average;
	uint16_t	osnr_min;
	uint16_t	osnr_max;
	uint16_t	esnr_average;
	uint16_t	esnr_min;
	uint16_t	esnr_max;
	int16_t	cfo_average;
	int16_t	cfo_min;
	int16_t	cfo_max;
	uint16_t	evm_average;
	uint16_t	evm_min;
	uint16_t	evm_max;
	uint16_t	sop_average;
	uint16_t	sop_min;
	uint16_t	sop_max;
	uint16_t	reserved_3;
	uint16_t	reserved_4;
	uint16_t	reserved_5;
	uint16_t	rx_angle_average_h;
	uint16_t	rx_angle_min_h;
	uint16_t	rx_angle_max_h;
	uint16_t	rx_angle_average_v;
	uint16_t	rx_angle_min_v;
	uint16_t	rx_angle_max_v;
	uint16_t	rx_gain_mism_average_h;
	uint16_t	rx_gain_mism_min_h;
	uint16_t	rx_gain_mism_max_h;
	uint16_t	rx_gain_mism_average_v;
	uint16_t	rx_gain_mism_min_v;
	uint16_t	rx_gain_mism_max_v;
	uint16_t	rx_skew_average_h;
	uint16_t	rx_skew_min_h;
	uint16_t	rx_skew_max_h;
	uint16_t	rx_skew_average_v;
	uint16_t	rx_skew_min_v;
	uint16_t	rx_skew_max_v;
	uint16_t	rx_dc_average_h;
	uint16_t	rx_dc_min_h;
	uint16_t	rx_dc_max_h;
	uint16_t	rx_dc_average_v;
	uint16_t	rx_dc_min_v;
	uint16_t	rx_dc_max_v;
	uint16_t	tx_angle_average_h;
	uint16_t	tx_angle_min_h;
	uint16_t	tx_angle_max_h;
	uint16_t	tx_angle_average_v;
	uint16_t	tx_angle_min_v;
	uint16_t	tx_angle_max_v;
	uint16_t	tx_gain_mism_average_h;
	uint16_t	tx_gain_mism_min_h;
	uint16_t	tx_gain_mism_max_h;
	uint16_t	tx_gain_mism_average_v;
	uint16_t	tx_gain_mism_min_v;
	uint16_t	tx_gain_mism_max_v;
	uint16_t	tx_skew_average_h;
	uint16_t	tx_skew_min_h;
	uint16_t	tx_skew_max_h;
	uint16_t	tx_skew_average_v;
	uint16_t	tx_skew_min_v;
	uint16_t	tx_skew_max_v;
	uint16_t	rx_csr_average_h;
	uint16_t	rx_csr_min_h;
	uint16_t	rx_csr_max_h;
	uint16_t	rx_csr_average_v;
	uint16_t	rx_csr_min_v;
	uint16_t	rx_csr_max_v;
	uint16_t	reserved;
} IPHI_GetLineOpticalChannelMonitorsAll_rsp_t;

void IPHI_GetLineOpticalChannelMonitorsAll (IPHI_GetLineOpticalChannelMonitorsAll_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	item;
} IPHI_GetLineOpticalChannelMonitorsItem_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint16_t	average;
	uint16_t	min;
	uint16_t	max;
} IPHI_GetLineOpticalChannelMonitorsItem_rsp_t;

void IPHI_GetLineOpticalChannelMonitorsItem (IPHI_GetLineOpticalChannelMonitorsItem_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	Ctrl;
	uint8_t	Vstep;
	uint16_t	CurrentV;
	uint8_t	AVSAnalysisMode;
	uint8_t	AVSRate;
	uint8_t	Prv;
	uint8_t	Reserved;
} IPHI_ControlAvs_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	AVSStatus;
	uint8_t	Flag;
	uint16_t	ROGoalVT1;
	uint16_t	ROGoalVT2;
	uint16_t	ROGoalVT3;
	uint16_t	RODropGoalVT1;
	uint16_t	RODropGoalVT2;
	uint16_t	RODropGoalVT3;
	uint16_t	ROMinCountVT1;
	uint16_t	ROMinCountVT2;
	uint16_t	ROMinCountVT3;
} IPHI_ControlAvs_rsp_t;

void IPHI_ControlAvs (IPHI_ControlAvs_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
	uint8_t	enable_ltx_monclk;
	uint8_t	reserved;
} IPHI_SetMonitorClocks_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
} IPHI_SetMonitorClocks_rsp_t;

void IPHI_SetMonitorClocks (IPHI_SetMonitorClocks_arg_t *arg);


typedef struct __attribute__ ((__packed__))
{
	ArgHeader	header;
} IPHI_GetMonitorClocks_arg_t;

typedef struct __attribute__ ((__packed__))
{
	RspHeader	header;
	uint8_t	enable_ltx_monclk;
	uint8_t	reserved;
} IPHI_GetMonitorClocks_rsp_t;

void IPHI_GetMonitorClocks (IPHI_GetMonitorClocks_arg_t *arg);


typedef union
{
	IPHI_Echo_arg_t IPHI_Echo_t;
	IPHI_ControlTask_arg_t IPHI_ControlTask_t;
	IPHI_ExceptionBacktrace_arg_t IPHI_ExceptionBacktrace_t;
	IPHI_Hlupgrade_arg_t IPHI_Hlupgrade_t;
	IPHI_GetLineSymbolRate_arg_t IPHI_GetLineSymbolRate_t;
	IPHI_ReadRegister_arg_t IPHI_ReadRegister_t;
	IPHI_WriteRegister_arg_t IPHI_WriteRegister_t;
	IPHI_UpdateOneRegister_arg_t IPHI_UpdateOneRegister_t;
	IPHI_ReadFirmwareInformation_arg_t IPHI_ReadFirmwareInformation_t;
	IPHI_GetGpioMap_arg_t IPHI_GetGpioMap_t;
	IPHI_SetGpioMap_arg_t IPHI_SetGpioMap_t;
	IPHI_GetGpio_arg_t IPHI_GetGpio_t;
	IPHI_SetGpio_arg_t IPHI_SetGpio_t;
	IPHI_GetChipId_arg_t IPHI_GetChipId_t;
	IPHI_GetCanopusCfecCompatibilityMode_arg_t IPHI_GetCanopusCfecCompatibilityMode_t;
	IPHI_SetCanopusCfecCompatibilityMode_arg_t IPHI_SetCanopusCfecCompatibilityMode_t;
	IPHI_SetTransceiverMode_arg_t IPHI_SetTransceiverMode_t;
	IPHI_SetLoopbackMode_arg_t IPHI_SetLoopbackMode_t;
	IPHI_GetLoopbackMode_arg_t IPHI_GetLoopbackMode_t;
	IPHI_SetHostBallMap_arg_t IPHI_SetHostBallMap_t;
	IPHI_SetHostDynamicReprovisioning_arg_t IPHI_SetHostDynamicReprovisioning_t;
	IPHI_GetTransceiverMode_arg_t IPHI_GetTransceiverMode_t;
	IPHI_GetHostBallMap_arg_t IPHI_GetHostBallMap_t;
	IPHI_SetOpticalMonitorTriggerSource_arg_t IPHI_SetOpticalMonitorTriggerSource_t;
	IPHI_SetPerformanceMonitorTriggerSource_arg_t IPHI_SetPerformanceMonitorTriggerSource_t;
	IPHI_GetOpticalMonitorTriggerSource_arg_t IPHI_GetOpticalMonitorTriggerSource_t;
	IPHI_GetPerformanceMonitorTriggerSource_arg_t IPHI_GetPerformanceMonitorTriggerSource_t;
	IPHI_TriggerMonitors_arg_t IPHI_TriggerMonitors_t;
	IPHI_SetPcsMode_arg_t IPHI_SetPcsMode_t;
	IPHI_GetPcsMode_arg_t IPHI_GetPcsMode_t;
	IPHI_ReStartLineIngressDsp_arg_t IPHI_ReStartLineIngressDsp_t;
	IPHI_ResetTransceiver_arg_t IPHI_ResetTransceiver_t;
	IPHI_GetFlexOMaintenanceSignalConfig_arg_t IPHI_GetFlexOMaintenanceSignalConfig_t;
	IPHI_SetFlexOMaintenanceSignalConfig_arg_t IPHI_SetFlexOMaintenanceSignalConfig_t;
	IPHI_GetOtnMaintenanceSignalConfig_arg_t IPHI_GetOtnMaintenanceSignalConfig_t;
	IPHI_SetOtnMaintenanceSignalConfig_arg_t IPHI_SetOtnMaintenanceSignalConfig_t;
	IPHI_SetClientSwap_arg_t IPHI_SetClientSwap_t;
	IPHI_GetClientSwap_arg_t IPHI_GetClientSwap_t;
	IPHI_SetEthernetFec_arg_t IPHI_SetEthernetFec_t;
	IPHI_GetEthernetFec_arg_t IPHI_GetEthernetFec_t;
	IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_arg_t IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_t;
	IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t IPHI_SetOtnHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnHardwareAlarmsInterfacesConfig_arg_t IPHI_GetOtnHardwareAlarmsInterfacesConfig_t;
	IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_arg_t IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_t;
	IPHI_SetEthernetHardwareAlarmsInterfacesConfig_arg_t IPHI_SetEthernetHardwareAlarmsInterfacesConfig_t;
	IPHI_GetEthernetHardwareAlarmsInterfacesConfig_arg_t IPHI_GetEthernetHardwareAlarmsInterfacesConfig_t;
	IPHI_GetFlexOHardwareAlarmsInterfacesConfig_arg_t IPHI_GetFlexOHardwareAlarmsInterfacesConfig_t;
	IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t IPHI_SetFlexOHardwareAlarmsInterfacesConfig_t;
	IPHI_GetFlexEHardwareAlarmsInterfacesConfig_arg_t IPHI_GetFlexEHardwareAlarmsInterfacesConfig_t;
	IPHI_SetFlexEHardwareAlarmsInterfacesConfig_arg_t IPHI_SetFlexEHardwareAlarmsInterfacesConfig_t;
	IPHI_SetGmpConsequentActionConfig_arg_t IPHI_SetGmpConsequentActionConfig_t;
	IPHI_GetGmpConsequentActionConfig_arg_t IPHI_GetGmpConsequentActionConfig_t;
	IPHI_SetEthernetConsequentActionsConfig_arg_t IPHI_SetEthernetConsequentActionsConfig_t;
	IPHI_GetEthernetConsequentActionsConfig_arg_t IPHI_GetEthernetConsequentActionsConfig_t;
	IPHI_SetFlexOConsequentActionsConfig_arg_t IPHI_SetFlexOConsequentActionsConfig_t;
	IPHI_GetFlexOConsequentActionsConfig_arg_t IPHI_GetFlexOConsequentActionsConfig_t;
	IPHI_SetEnableConsequentActions_arg_t IPHI_SetEnableConsequentActions_t;
	IPHI_GetEnableConsequentActions_arg_t IPHI_GetEnableConsequentActions_t;
	IPHI_SetEthernetMaintenanceSignalConfig_arg_t IPHI_SetEthernetMaintenanceSignalConfig_t;
	IPHI_GetEthernetMaintenanceSignalConfig_arg_t IPHI_GetEthernetMaintenanceSignalConfig_t;
	IPHI_GetOtnOhpPmCounters_arg_t IPHI_GetOtnOhpPmCounters_t;
	IPHI_SetFlexoGroupConfig_arg_t IPHI_SetFlexoGroupConfig_t;
	IPHI_GetFlexoGroupConfig_arg_t IPHI_GetFlexoGroupConfig_t;
	IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t IPHI_GetFlexOOhpSinkFieldsAccepted_t;
	IPHI_SetPcsFramePauseConfig_arg_t IPHI_SetPcsFramePauseConfig_t;
	IPHI_GetPcsFramePauseConfig_arg_t IPHI_GetPcsFramePauseConfig_t;
	IPHI_SetOverrideDefaultConfig_arg_t IPHI_SetOverrideDefaultConfig_t;
	IPHI_GetLineEgressLaneAnalogAttenuation_arg_t IPHI_GetLineEgressLaneAnalogAttenuation_t;
	IPHI_SetLineEgressLaneAnalogAttenuation_arg_t IPHI_SetLineEgressLaneAnalogAttenuation_t;
	IPHI_GetLineEgressLowSrLaneAttenuation_arg_t IPHI_GetLineEgressLowSrLaneAttenuation_t;
	IPHI_SetLineEgressLowSrLaneAttenuation_arg_t IPHI_SetLineEgressLowSrLaneAttenuation_t;
	IPHI_SetLineEgressLowSrFilterCoefficients_arg_t IPHI_SetLineEgressLowSrFilterCoefficients_t;
	IPHI_GetLineEgressLowSrFilterCoefficients_arg_t IPHI_GetLineEgressLowSrFilterCoefficients_t;
	IPHI_SetLineEgressLowSrLaneSkew_arg_t IPHI_SetLineEgressLowSrLaneSkew_t;
	IPHI_GetLineEgressLowSrLaneSkew_arg_t IPHI_GetLineEgressLowSrLaneSkew_t;
	IPHI_SetLineEgressHighSrFilterCoefficients_arg_t IPHI_SetLineEgressHighSrFilterCoefficients_t;
	IPHI_GetLineEgressHighSrFilterCoefficients_arg_t IPHI_GetLineEgressHighSrFilterCoefficients_t;
	IPHI_GetLineEgressHighSrLaneSkew_arg_t IPHI_GetLineEgressHighSrLaneSkew_t;
	IPHI_SetLineEgressHighSrLaneSkew_arg_t IPHI_SetLineEgressHighSrLaneSkew_t;
	IPHI_SetLineEgressHighSrPulseShaping_arg_t IPHI_SetLineEgressHighSrPulseShaping_t;
	IPHI_SetLineEgressHighSrPreEmphasis_arg_t IPHI_SetLineEgressHighSrPreEmphasis_t;
	IPHI_SetLineEgressHighSrLaneAmplitude_arg_t IPHI_SetLineEgressHighSrLaneAmplitude_t;
	IPHI_GetLineEgressHighSrLaneAmplitude_arg_t IPHI_GetLineEgressHighSrLaneAmplitude_t;
	IPHI_SetLineEgressLaneReassignment_arg_t IPHI_SetLineEgressLaneReassignment_t;
	IPHI_GetLineEgressLaneReassignment_arg_t IPHI_GetLineEgressLaneReassignment_t;
	IPHI_GetLineEgressHighSrPulseShaping_arg_t IPHI_GetLineEgressHighSrPulseShaping_t;
	IPHI_GetLineEgressHighSrPreEmphasis_arg_t IPHI_GetLineEgressHighSrPreEmphasis_t;
	IPHI_SetLineEgressLaneMute_arg_t IPHI_SetLineEgressLaneMute_t;
	IPHI_GetLineEgressLaneMute_arg_t IPHI_GetLineEgressLaneMute_t;
	IPHI_SetLineEgressLanePolarity_arg_t IPHI_SetLineEgressLanePolarity_t;
	IPHI_GetLineEgressLanePolarity_arg_t IPHI_GetLineEgressLanePolarity_t;
	IPHI_SetLineEgressHighSrFrequencyMaskBoost_arg_t IPHI_SetLineEgressHighSrFrequencyMaskBoost_t;
	IPHI_GetIngressSmState_arg_t IPHI_GetIngressSmState_t;
	IPHI_GetLineIngressDspStatus_arg_t IPHI_GetLineIngressDspStatus_t;
	IPHI_SetLineIngressCcrBypass_arg_t IPHI_SetLineIngressCcrBypass_t;
	IPHI_GetLineIngressCcrBypass_arg_t IPHI_GetLineIngressCcrBypass_t;
	IPHI_SetLineIngressSkew_arg_t IPHI_SetLineIngressSkew_t;
	IPHI_GetLineIngressSkew_arg_t IPHI_GetLineIngressSkew_t;
	IPHI_SetLineIngressMatrixRotator_arg_t IPHI_SetLineIngressMatrixRotator_t;
	IPHI_GetLineIngressMatrixRotator_arg_t IPHI_GetLineIngressMatrixRotator_t;
	IPHI_SetLineIngressFleCdRange_arg_t IPHI_SetLineIngressFleCdRange_t;
	IPHI_GetLineIngressBcdFilter_arg_t IPHI_GetLineIngressBcdFilter_t;
	IPHI_SetLineIngressBcdFilter_arg_t IPHI_SetLineIngressBcdFilter_t;
	IPHI_SetLineIngressBps_arg_t IPHI_SetLineIngressBps_t;
	IPHI_GetLineIngressBps_arg_t IPHI_GetLineIngressBps_t;
	IPHI_GetLineIngressAgcStatus_arg_t IPHI_GetLineIngressAgcStatus_t;
	IPHI_SetLineIngressAgcConfig_arg_t IPHI_SetLineIngressAgcConfig_t;
	IPHI_GetLineIngressAgcConfig_arg_t IPHI_GetLineIngressAgcConfig_t;
	IPHI_SetLineIngressLosConfig_arg_t IPHI_SetLineIngressLosConfig_t;
	IPHI_GetLineIngressLosConfig_arg_t IPHI_GetLineIngressLosConfig_t;
	IPHI_GetLineIngressFleCdRange_arg_t IPHI_GetLineIngressFleCdRange_t;
	IPHI_GetHostFastRelockMode_arg_t IPHI_GetHostFastRelockMode_t;
	IPHI_GetHostEgressLanePolarity_arg_t IPHI_GetHostEgressLanePolarity_t;
	IPHI_SetHostEgressLanePolarity_arg_t IPHI_SetHostEgressLanePolarity_t;
	IPHI_GetHostHistogram_arg_t IPHI_GetHostHistogram_t;
	IPHI_RelinkHostEgress_arg_t IPHI_RelinkHostEgress_t;
	IPHI_GetHostRxStatus_arg_t IPHI_GetHostRxStatus_t;
	IPHI_GetHostPulseResponse_arg_t IPHI_GetHostPulseResponse_t;
	IPHI_SetHostFastRelockMode_arg_t IPHI_SetHostFastRelockMode_t;
	IPHI_GetHostIngressLanePolarity_arg_t IPHI_GetHostIngressLanePolarity_t;
	IPHI_SetHostIngressLanePolarity_arg_t IPHI_SetHostIngressLanePolarity_t;
	IPHI_SetHostIngressLaneMute_arg_t IPHI_SetHostIngressLaneMute_t;
	IPHI_GetHostIngressLaneMute_arg_t IPHI_GetHostIngressLaneMute_t;
	IPHI_SetHostIngressFilterCoefficients_arg_t IPHI_SetHostIngressFilterCoefficients_t;
	IPHI_GetHostIngressFilterCoefficients_arg_t IPHI_GetHostIngressFilterCoefficients_t;
	IPHI_SetZrOhpMsiConfig_arg_t IPHI_SetZrOhpMsiConfig_t;
	IPHI_GetZrOhpMsiConfig_arg_t IPHI_GetZrOhpMsiConfig_t;
	IPHI_GetZrOhpMsiAccepted_arg_t IPHI_GetZrOhpMsiAccepted_t;
	IPHI_GetPcsMlgAlignmentMarkers_arg_t IPHI_GetPcsMlgAlignmentMarkers_t;
	IPHI_SetPcsMlgAlignmentMarkers_arg_t IPHI_SetPcsMlgAlignmentMarkers_t;
	IPHI_SetOtnOhpSourceStat_arg_t IPHI_SetOtnOhpSourceStat_t;
	IPHI_SetOtnOhpSourceBip8_arg_t IPHI_SetOtnOhpSourceBip8_t;
	IPHI_SetOtnOhpSourceBeiBiae_arg_t IPHI_SetOtnOhpSourceBeiBiae_t;
	IPHI_SetOtnOhpSourceBdi_arg_t IPHI_SetOtnOhpSourceBdi_t;
	IPHI_SetOtnOhpSinkFtflAcceptedMask_arg_t IPHI_SetOtnOhpSinkFtflAcceptedMask_t;
	IPHI_GetOtnOhpSourceStat_arg_t IPHI_GetOtnOhpSourceStat_t;
	IPHI_GetOtnOhpSourceBip8_arg_t IPHI_GetOtnOhpSourceBip8_t;
	IPHI_GetOtnOhpSourceBeiBiae_arg_t IPHI_GetOtnOhpSourceBeiBiae_t;
	IPHI_GetOtnOhpSourceBdi_arg_t IPHI_GetOtnOhpSourceBdi_t;
	IPHI_GetOtnOhpSinkFtflAcceptedMask_arg_t IPHI_GetOtnOhpSinkFtflAcceptedMask_t;
	IPHI_SetOtnOhpSourcePt_arg_t IPHI_SetOtnOhpSourcePt_t;
	IPHI_GetOtnOhpSourcePt_arg_t IPHI_GetOtnOhpSourcePt_t;
	IPHI_SetOtnOhpSinkDdegThreshold_arg_t IPHI_SetOtnOhpSinkDdegThreshold_t;
	IPHI_GetOtnOhpSinkDdegThreshold_arg_t IPHI_GetOtnOhpSinkDdegThreshold_t;
	IPHI_SetOtnOhpSourceFtfl_arg_t IPHI_SetOtnOhpSourceFtfl_t;
	IPHI_GetOtnOhpSourceFtfl_arg_t IPHI_GetOtnOhpSourceFtfl_t;
	IPHI_SetOtnOhpLayerReorder_arg_t IPHI_SetOtnOhpLayerReorder_t;
	IPHI_GetOtnOhpLayerReorder_arg_t IPHI_GetOtnOhpLayerReorder_t;
	IPHI_SetOtnOhpSinkMode_arg_t IPHI_SetOtnOhpSinkMode_t;
	IPHI_GetOtnOhpSinkMode_arg_t IPHI_GetOtnOhpSinkMode_t;
	IPHI_SetOtnOhpDmMode_arg_t IPHI_SetOtnOhpDmMode_t;
	IPHI_GetOtnOhpDmMode_arg_t IPHI_GetOtnOhpDmMode_t;
	IPHI_RunOtnOhpDm_arg_t IPHI_RunOtnOhpDm_t;
	IPHI_SetFlexOOhpSourceMode_arg_t IPHI_SetFlexOOhpSourceMode_t;
	IPHI_GetFlexOOhpSourceMode_arg_t IPHI_GetFlexOOhpSourceMode_t;
	IPHI_SetFlexOOhpSinkFieldsExpected_arg_t IPHI_SetFlexOOhpSinkFieldsExpected_t;
	IPHI_GetFlexOOhpSinkFieldsExpected_arg_t IPHI_GetFlexOOhpSinkFieldsExpected_t;
	IPHI_SetFlexEOhpSinkFieldsExpected_arg_t IPHI_SetFlexEOhpSinkFieldsExpected_t;
	IPHI_GetFlexEOhpSinkFieldsExpected_arg_t IPHI_GetFlexEOhpSinkFieldsExpected_t;
	IPHI_GetFlexEOhpSinkFieldsAccepted_arg_t IPHI_GetFlexEOhpSinkFieldsAccepted_t;
	IPHI_SetOtnOhpSourceApsChannels_arg_t IPHI_SetOtnOhpSourceApsChannels_t;
	IPHI_GetOtnOhpSourceApsChannels_arg_t IPHI_GetOtnOhpSourceApsChannels_t;
	IPHI_SetOtnOhpSourceTti_arg_t IPHI_SetOtnOhpSourceTti_t;
	IPHI_GetOtnOhpSourceTti_arg_t IPHI_GetOtnOhpSourceTti_t;
	IPHI_GetOtnOhpSinkTtiAccepted_arg_t IPHI_GetOtnOhpSinkTtiAccepted_t;
	IPHI_GetOtnOhpSinkTtiExpected_arg_t IPHI_GetOtnOhpSinkTtiExpected_t;
	IPHI_SetOtnOhpSinkTtiExpected_arg_t IPHI_SetOtnOhpSinkTtiExpected_t;
	IPHI_GetOtnOhpSinkPtExpected_arg_t IPHI_GetOtnOhpSinkPtExpected_t;
	IPHI_SetOtnOhpSinkPtExpected_arg_t IPHI_SetOtnOhpSinkPtExpected_t;
	IPHI_GetOtnOhpSinkPtAccepted_arg_t IPHI_GetOtnOhpSinkPtAccepted_t;
	IPHI_GetOtnOhpSinkApsChannels_arg_t IPHI_GetOtnOhpSinkApsChannels_t;
	IPHI_SetOtnOhpSinkMsiExpected_arg_t IPHI_SetOtnOhpSinkMsiExpected_t;
	IPHI_GetOtnOhpSinkMsiExpected_arg_t IPHI_GetOtnOhpSinkMsiExpected_t;
	IPHI_GetOtnOhpSinkMsiAccepted_arg_t IPHI_GetOtnOhpSinkMsiAccepted_t;
	IPHI_SetOtnOhpSourceMsi_arg_t IPHI_SetOtnOhpSourceMsi_t;
	IPHI_GetOtnOhpSourceMsi_arg_t IPHI_GetOtnOhpSourceMsi_t;
	IPHI_SetOtnOhpSourceCsf_arg_t IPHI_SetOtnOhpSourceCsf_t;
	IPHI_GetOtnOhpSourceCsf_arg_t IPHI_GetOtnOhpSourceCsf_t;
	IPHI_GetOtnOhpSinkFtflAccepted_arg_t IPHI_GetOtnOhpSinkFtflAccepted_t;
	IPHI_LoadOhaFw_arg_t IPHI_LoadOhaFw_t;
	IPHI_GetOhaFw_arg_t IPHI_GetOhaFw_t;
	IPHI_SetOhaFw_arg_t IPHI_SetOhaFw_t;
	IPHI_GetOhaFwVersion_arg_t IPHI_GetOhaFwVersion_t;
	IPHI_SetOhaGlobalConfig_arg_t IPHI_SetOhaGlobalConfig_t;
	IPHI_GetOhaGlobalConfig_arg_t IPHI_GetOhaGlobalConfig_t;
	IPHI_GetOhaGlobalStatus_arg_t IPHI_GetOhaGlobalStatus_t;
	IPHI_SetOtnOhaConfig_arg_t IPHI_SetOtnOhaConfig_t;
	IPHI_GetOtnOhaConfig_arg_t IPHI_GetOtnOhaConfig_t;
	IPHI_SetFlexeOhaConfig_arg_t IPHI_SetFlexeOhaConfig_t;
	IPHI_GetFlexeOhaConfig_arg_t IPHI_GetFlexeOhaConfig_t;
	IPHI_SetFlexoOhaConfig_arg_t IPHI_SetFlexoOhaConfig_t;
	IPHI_GetFlexoOhaConfig_arg_t IPHI_GetFlexoOhaConfig_t;
	IPHI_GetCoreOfecTestPatternCheckerStatistics_arg_t IPHI_GetCoreOfecTestPatternCheckerStatistics_t;
	IPHI_GetCoreOfecTestPatternCheckerConfig_arg_t IPHI_GetCoreOfecTestPatternCheckerConfig_t;
	IPHI_GetCoreOfecTestPatternGeneratorConfig_arg_t IPHI_GetCoreOfecTestPatternGeneratorConfig_t;
	IPHI_SetCoreOfecTestPatternCheckerConfig_arg_t IPHI_SetCoreOfecTestPatternCheckerConfig_t;
	IPHI_SetCoreOfecTestPatternGeneratorConfig_arg_t IPHI_SetCoreOfecTestPatternGeneratorConfig_t;
	IPHI_GetLineOfecFramedTestPatternCheckerConfig_arg_t IPHI_GetLineOfecFramedTestPatternCheckerConfig_t;
	IPHI_GetLineOfecFramedTestPatternGeneratorConfig_arg_t IPHI_GetLineOfecFramedTestPatternGeneratorConfig_t;
	IPHI_SetLineOfecFramedTestPatternCheckerConfig_arg_t IPHI_SetLineOfecFramedTestPatternCheckerConfig_t;
	IPHI_SetLineOfecFramedTestPatternGeneratorConfig_arg_t IPHI_SetLineOfecFramedTestPatternGeneratorConfig_t;
	IPHI_GetCoreCfecTestPatternCheckerStatistics_arg_t IPHI_GetCoreCfecTestPatternCheckerStatistics_t;
	IPHI_SetPcsTestPatternGeneratorConfig_arg_t IPHI_SetPcsTestPatternGeneratorConfig_t;
	IPHI_GetPcsTestPatternGeneratorConfig_arg_t IPHI_GetPcsTestPatternGeneratorConfig_t;
	IPHI_SetPcsTestPatternCheckerConfig_arg_t IPHI_SetPcsTestPatternCheckerConfig_t;
	IPHI_GetPcsTestPatternCheckerConfig_arg_t IPHI_GetPcsTestPatternCheckerConfig_t;
	IPHI_GetPcsTestPatternCheckerStatistics_arg_t IPHI_GetPcsTestPatternCheckerStatistics_t;
	IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t IPHI_SetCoreCfecTestPatternCheckerConfig_t;
	IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t IPHI_SetCoreCfecTestPatternGeneratorConfig_t;
	IPHI_GetCoreCfecTestPatternCheckerConfig_arg_t IPHI_GetCoreCfecTestPatternCheckerConfig_t;
	IPHI_GetCoreCfecTestPatternGeneratorConfig_arg_t IPHI_GetCoreCfecTestPatternGeneratorConfig_t;
	IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t IPHI_SetHostUnframedTestPatternGeneratorConfig_t;
	IPHI_GetHostUnframedTestPatternGeneratorConfig_arg_t IPHI_GetHostUnframedTestPatternGeneratorConfig_t;
	IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t IPHI_SetHostUnframedTestPatternCheckerConfig_t;
	IPHI_GetHostUnframedTestPatternCheckerConfig_arg_t IPHI_GetHostUnframedTestPatternCheckerConfig_t;
	IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t IPHI_SetOtuServerTestPatternGeneratorConfig_t;
	IPHI_SetOtuServerTestPatternCheckerConfig_arg_t IPHI_SetOtuServerTestPatternCheckerConfig_t;
	IPHI_GetOtuServerTestPatternGeneratorConfig_arg_t IPHI_GetOtuServerTestPatternGeneratorConfig_t;
	IPHI_GetOtuServerTestPatternCheckerConfig_arg_t IPHI_GetOtuServerTestPatternCheckerConfig_t;
	IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t IPHI_SetOtuClientTestPatternGeneratorConfig_t;
	IPHI_SetOtuClientTestPatternCheckerConfig_arg_t IPHI_SetOtuClientTestPatternCheckerConfig_t;
	IPHI_GetOtuClientTestPatternGeneratorConfig_arg_t IPHI_GetOtuClientTestPatternGeneratorConfig_t;
	IPHI_GetOtuClientTestPatternCheckerConfig_arg_t IPHI_GetOtuClientTestPatternCheckerConfig_t;
	IPHI_GetOtuTestPatternCheckerStatistics_arg_t IPHI_GetOtuTestPatternCheckerStatistics_t;
	IPHI_SetHostUnframedStandardPatternGeneratorConfig_arg_t IPHI_SetHostUnframedStandardPatternGeneratorConfig_t;
	IPHI_GetHostUnframedStandardPatternGeneratorConfig_arg_t IPHI_GetHostUnframedStandardPatternGeneratorConfig_t;
	IPHI_SetHostUnframedCustomPatternGeneratorConfig_arg_t IPHI_SetHostUnframedCustomPatternGeneratorConfig_t;
	IPHI_GetHostUnframedCustomPatternGeneratorConfig_arg_t IPHI_GetHostUnframedCustomPatternGeneratorConfig_t;
	IPHI_SetHostUnframedCustomPatternCheckerConfig_arg_t IPHI_SetHostUnframedCustomPatternCheckerConfig_t;
	IPHI_GetHostUnframedCustomPatternCheckerConfig_arg_t IPHI_GetHostUnframedCustomPatternCheckerConfig_t;
	IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t IPHI_GetHostUnframedTestPatternCheckerStatistics_t;
	IPHI_GetIngressSmInformation_arg_t IPHI_GetIngressSmInformation_t;
	IPHI_GetFawErrorStatistics_arg_t IPHI_GetFawErrorStatistics_t;
	IPHI_GetErrorCorrectionStatistics_arg_t IPHI_GetErrorCorrectionStatistics_t;
	IPHI_GetPcsErrorStatistics_arg_t IPHI_GetPcsErrorStatistics_t;
	IPHI_GetFawErrorStatisticsOccurrenceInfo_arg_t IPHI_GetFawErrorStatisticsOccurrenceInfo_t;
	IPHI_GetPcsErrorStatisticsOccurrenceInfo_arg_t IPHI_GetPcsErrorStatisticsOccurrenceInfo_t;
	IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_arg_t IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_t;
	IPHI_GetEthernetIdleTrafficTimer_arg_t IPHI_GetEthernetIdleTrafficTimer_t;
	IPHI_SetEthernetIdleTrafficTimer_arg_t IPHI_SetEthernetIdleTrafficTimer_t;
	IPHI_GetEthernetBjAmConfig_arg_t IPHI_GetEthernetBjAmConfig_t;
	IPHI_SetEthernetBjAmConfig_arg_t IPHI_SetEthernetBjAmConfig_t;
	IPHI_SetEthernetMaxFrameLength_arg_t IPHI_SetEthernetMaxFrameLength_t;
	IPHI_GetEthernetMaxFrameLength_arg_t IPHI_GetEthernetMaxFrameLength_t;
	IPHI_GetEthernetCounters_arg_t IPHI_GetEthernetCounters_t;
	IPHI_ReadEthernetPacketTrap_arg_t IPHI_ReadEthernetPacketTrap_t;
	IPHI_GetEthernetPacketTrapConfig_arg_t IPHI_GetEthernetPacketTrapConfig_t;
	IPHI_SetEthernetPacketTrapConfig_arg_t IPHI_SetEthernetPacketTrapConfig_t;
	IPHI_GetOtnOhpAlarms_arg_t IPHI_GetOtnOhpAlarms_t;
	IPHI_GetOtnAlarms_arg_t IPHI_GetOtnAlarms_t;
	IPHI_GetOtnGmpAlarms_arg_t IPHI_GetOtnGmpAlarms_t;
	IPHI_GetEthernetAlarms_arg_t IPHI_GetEthernetAlarms_t;
	IPHI_GetFlexOAlarms_arg_t IPHI_GetFlexOAlarms_t;
	IPHI_GetFlexEAlarms_arg_t IPHI_GetFlexEAlarms_t;
	IPHI_GetTemperature_arg_t IPHI_GetTemperature_t;
	IPHI_ReadLinePowerSupply_arg_t IPHI_ReadLinePowerSupply_t;
	IPHI_ReleaseDiagnosticUnit_arg_t IPHI_ReleaseDiagnosticUnit_t;
	IPHI_GetDuFcrCapture_arg_t IPHI_GetDuFcrCapture_t;
	IPHI_GetDuAdcCapture_arg_t IPHI_GetDuAdcCapture_t;
	IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_arg_t IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_t;
	IPHI_SetOpticalMonitorsConfig_arg_t IPHI_SetOpticalMonitorsConfig_t;
	IPHI_GetLineOpticalChannelMonitorsAll_arg_t IPHI_GetLineOpticalChannelMonitorsAll_t;
	IPHI_GetLineOpticalChannelMonitorsItem_arg_t IPHI_GetLineOpticalChannelMonitorsItem_t;
	IPHI_ControlAvs_arg_t IPHI_ControlAvs_t;
	IPHI_SetMonitorClocks_arg_t IPHI_SetMonitorClocks_t;
	IPHI_GetMonitorClocks_arg_t IPHI_GetMonitorClocks_t;
} DenebApi_arg_t;

typedef union
{
	IPHI_Echo_rsp_t IPHI_Echo_t;
	IPHI_ControlTask_rsp_t IPHI_ControlTask_t;
	IPHI_ExceptionBacktrace_rsp_t IPHI_ExceptionBacktrace_t;
	IPHI_Hlupgrade_rsp_t IPHI_Hlupgrade_t;
	IPHI_GetLineSymbolRate_rsp_t IPHI_GetLineSymbolRate_t;
	IPHI_ReadRegister_rsp_t IPHI_ReadRegister_t;
	IPHI_WriteRegister_rsp_t IPHI_WriteRegister_t;
	IPHI_UpdateOneRegister_rsp_t IPHI_UpdateOneRegister_t;
	IPHI_ReadFirmwareInformation_rsp_t IPHI_ReadFirmwareInformation_t;
	IPHI_GetGpioMap_rsp_t IPHI_GetGpioMap_t;
	IPHI_SetGpioMap_rsp_t IPHI_SetGpioMap_t;
	IPHI_GetGpio_rsp_t IPHI_GetGpio_t;
	IPHI_SetGpio_rsp_t IPHI_SetGpio_t;
	IPHI_GetChipId_rsp_t IPHI_GetChipId_t;
	IPHI_GetCanopusCfecCompatibilityMode_rsp_t IPHI_GetCanopusCfecCompatibilityMode_t;
	IPHI_SetCanopusCfecCompatibilityMode_rsp_t IPHI_SetCanopusCfecCompatibilityMode_t;
	IPHI_SetTransceiverMode_rsp_t IPHI_SetTransceiverMode_t;
	IPHI_SetLoopbackMode_rsp_t IPHI_SetLoopbackMode_t;
	IPHI_GetLoopbackMode_rsp_t IPHI_GetLoopbackMode_t;
	IPHI_SetHostBallMap_rsp_t IPHI_SetHostBallMap_t;
	IPHI_SetHostDynamicReprovisioning_rsp_t IPHI_SetHostDynamicReprovisioning_t;
	IPHI_GetTransceiverMode_rsp_t IPHI_GetTransceiverMode_t;
	IPHI_GetHostBallMap_rsp_t IPHI_GetHostBallMap_t;
	IPHI_SetOpticalMonitorTriggerSource_rsp_t IPHI_SetOpticalMonitorTriggerSource_t;
	IPHI_SetPerformanceMonitorTriggerSource_rsp_t IPHI_SetPerformanceMonitorTriggerSource_t;
	IPHI_GetOpticalMonitorTriggerSource_rsp_t IPHI_GetOpticalMonitorTriggerSource_t;
	IPHI_GetPerformanceMonitorTriggerSource_rsp_t IPHI_GetPerformanceMonitorTriggerSource_t;
	IPHI_TriggerMonitors_rsp_t IPHI_TriggerMonitors_t;
	IPHI_SetPcsMode_rsp_t IPHI_SetPcsMode_t;
	IPHI_GetPcsMode_rsp_t IPHI_GetPcsMode_t;
	IPHI_ReStartLineIngressDsp_rsp_t IPHI_ReStartLineIngressDsp_t;
	IPHI_ResetTransceiver_rsp_t IPHI_ResetTransceiver_t;
	IPHI_GetFlexOMaintenanceSignalConfig_rsp_t IPHI_GetFlexOMaintenanceSignalConfig_t;
	IPHI_SetFlexOMaintenanceSignalConfig_rsp_t IPHI_SetFlexOMaintenanceSignalConfig_t;
	IPHI_GetOtnMaintenanceSignalConfig_rsp_t IPHI_GetOtnMaintenanceSignalConfig_t;
	IPHI_SetOtnMaintenanceSignalConfig_rsp_t IPHI_SetOtnMaintenanceSignalConfig_t;
	IPHI_SetClientSwap_rsp_t IPHI_SetClientSwap_t;
	IPHI_GetClientSwap_rsp_t IPHI_GetClientSwap_t;
	IPHI_SetEthernetFec_rsp_t IPHI_SetEthernetFec_t;
	IPHI_GetEthernetFec_rsp_t IPHI_GetEthernetFec_t;
	IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetOtnOhpHardwareAlarmsInterfacesConfig_t;
	IPHI_SetOtnHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetOtnHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetOtnHardwareAlarmsInterfacesConfig_t;
	IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_t;
	IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetOtnGmpHardwareAlarmsInterfacesConfig_t;
	IPHI_SetEthernetHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetEthernetHardwareAlarmsInterfacesConfig_t;
	IPHI_GetEthernetHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetEthernetHardwareAlarmsInterfacesConfig_t;
	IPHI_GetFlexOHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetFlexOHardwareAlarmsInterfacesConfig_t;
	IPHI_SetFlexOHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetFlexOHardwareAlarmsInterfacesConfig_t;
	IPHI_GetFlexEHardwareAlarmsInterfacesConfig_rsp_t IPHI_GetFlexEHardwareAlarmsInterfacesConfig_t;
	IPHI_SetFlexEHardwareAlarmsInterfacesConfig_rsp_t IPHI_SetFlexEHardwareAlarmsInterfacesConfig_t;
	IPHI_SetGmpConsequentActionConfig_rsp_t IPHI_SetGmpConsequentActionConfig_t;
	IPHI_GetGmpConsequentActionConfig_rsp_t IPHI_GetGmpConsequentActionConfig_t;
	IPHI_SetEthernetConsequentActionsConfig_rsp_t IPHI_SetEthernetConsequentActionsConfig_t;
	IPHI_GetEthernetConsequentActionsConfig_rsp_t IPHI_GetEthernetConsequentActionsConfig_t;
	IPHI_SetFlexOConsequentActionsConfig_rsp_t IPHI_SetFlexOConsequentActionsConfig_t;
	IPHI_GetFlexOConsequentActionsConfig_rsp_t IPHI_GetFlexOConsequentActionsConfig_t;
	IPHI_SetEnableConsequentActions_rsp_t IPHI_SetEnableConsequentActions_t;
	IPHI_GetEnableConsequentActions_rsp_t IPHI_GetEnableConsequentActions_t;
	IPHI_SetEthernetMaintenanceSignalConfig_rsp_t IPHI_SetEthernetMaintenanceSignalConfig_t;
	IPHI_GetEthernetMaintenanceSignalConfig_rsp_t IPHI_GetEthernetMaintenanceSignalConfig_t;
	IPHI_GetOtnOhpPmCounters_rsp_t IPHI_GetOtnOhpPmCounters_t;
	IPHI_SetFlexoGroupConfig_rsp_t IPHI_SetFlexoGroupConfig_t;
	IPHI_GetFlexoGroupConfig_rsp_t IPHI_GetFlexoGroupConfig_t;
	IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t IPHI_GetFlexOOhpSinkFieldsAccepted_t;
	IPHI_SetPcsFramePauseConfig_rsp_t IPHI_SetPcsFramePauseConfig_t;
	IPHI_GetPcsFramePauseConfig_rsp_t IPHI_GetPcsFramePauseConfig_t;
	IPHI_SetOverrideDefaultConfig_rsp_t IPHI_SetOverrideDefaultConfig_t;
	IPHI_GetLineEgressLaneAnalogAttenuation_rsp_t IPHI_GetLineEgressLaneAnalogAttenuation_t;
	IPHI_SetLineEgressLaneAnalogAttenuation_rsp_t IPHI_SetLineEgressLaneAnalogAttenuation_t;
	IPHI_GetLineEgressLowSrLaneAttenuation_rsp_t IPHI_GetLineEgressLowSrLaneAttenuation_t;
	IPHI_SetLineEgressLowSrLaneAttenuation_rsp_t IPHI_SetLineEgressLowSrLaneAttenuation_t;
	IPHI_SetLineEgressLowSrFilterCoefficients_rsp_t IPHI_SetLineEgressLowSrFilterCoefficients_t;
	IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t IPHI_GetLineEgressLowSrFilterCoefficients_t;
	IPHI_SetLineEgressLowSrLaneSkew_rsp_t IPHI_SetLineEgressLowSrLaneSkew_t;
	IPHI_GetLineEgressLowSrLaneSkew_rsp_t IPHI_GetLineEgressLowSrLaneSkew_t;
	IPHI_SetLineEgressHighSrFilterCoefficients_rsp_t IPHI_SetLineEgressHighSrFilterCoefficients_t;
	IPHI_GetLineEgressHighSrFilterCoefficients_rsp_t IPHI_GetLineEgressHighSrFilterCoefficients_t;
	IPHI_GetLineEgressHighSrLaneSkew_rsp_t IPHI_GetLineEgressHighSrLaneSkew_t;
	IPHI_SetLineEgressHighSrLaneSkew_rsp_t IPHI_SetLineEgressHighSrLaneSkew_t;
	IPHI_SetLineEgressHighSrPulseShaping_rsp_t IPHI_SetLineEgressHighSrPulseShaping_t;
	IPHI_SetLineEgressHighSrPreEmphasis_rsp_t IPHI_SetLineEgressHighSrPreEmphasis_t;
	IPHI_SetLineEgressHighSrLaneAmplitude_rsp_t IPHI_SetLineEgressHighSrLaneAmplitude_t;
	IPHI_GetLineEgressHighSrLaneAmplitude_rsp_t IPHI_GetLineEgressHighSrLaneAmplitude_t;
	IPHI_SetLineEgressLaneReassignment_rsp_t IPHI_SetLineEgressLaneReassignment_t;
	IPHI_GetLineEgressLaneReassignment_rsp_t IPHI_GetLineEgressLaneReassignment_t;
	IPHI_GetLineEgressHighSrPulseShaping_rsp_t IPHI_GetLineEgressHighSrPulseShaping_t;
	IPHI_GetLineEgressHighSrPreEmphasis_rsp_t IPHI_GetLineEgressHighSrPreEmphasis_t;
	IPHI_SetLineEgressLaneMute_rsp_t IPHI_SetLineEgressLaneMute_t;
	IPHI_GetLineEgressLaneMute_rsp_t IPHI_GetLineEgressLaneMute_t;
	IPHI_SetLineEgressLanePolarity_rsp_t IPHI_SetLineEgressLanePolarity_t;
	IPHI_GetLineEgressLanePolarity_rsp_t IPHI_GetLineEgressLanePolarity_t;
	IPHI_SetLineEgressHighSrFrequencyMaskBoost_rsp_t IPHI_SetLineEgressHighSrFrequencyMaskBoost_t;
	IPHI_GetIngressSmState_rsp_t IPHI_GetIngressSmState_t;
	IPHI_GetLineIngressDspStatus_rsp_t IPHI_GetLineIngressDspStatus_t;
	IPHI_SetLineIngressCcrBypass_rsp_t IPHI_SetLineIngressCcrBypass_t;
	IPHI_GetLineIngressCcrBypass_rsp_t IPHI_GetLineIngressCcrBypass_t;
	IPHI_SetLineIngressSkew_rsp_t IPHI_SetLineIngressSkew_t;
	IPHI_GetLineIngressSkew_rsp_t IPHI_GetLineIngressSkew_t;
	IPHI_SetLineIngressMatrixRotator_rsp_t IPHI_SetLineIngressMatrixRotator_t;
	IPHI_GetLineIngressMatrixRotator_rsp_t IPHI_GetLineIngressMatrixRotator_t;
	IPHI_SetLineIngressFleCdRange_rsp_t IPHI_SetLineIngressFleCdRange_t;
	IPHI_GetLineIngressBcdFilter_rsp_t IPHI_GetLineIngressBcdFilter_t;
	IPHI_SetLineIngressBcdFilter_rsp_t IPHI_SetLineIngressBcdFilter_t;
	IPHI_SetLineIngressBps_rsp_t IPHI_SetLineIngressBps_t;
	IPHI_GetLineIngressBps_rsp_t IPHI_GetLineIngressBps_t;
	IPHI_GetLineIngressAgcStatus_rsp_t IPHI_GetLineIngressAgcStatus_t;
	IPHI_SetLineIngressAgcConfig_rsp_t IPHI_SetLineIngressAgcConfig_t;
	IPHI_GetLineIngressAgcConfig_rsp_t IPHI_GetLineIngressAgcConfig_t;
	IPHI_SetLineIngressLosConfig_rsp_t IPHI_SetLineIngressLosConfig_t;
	IPHI_GetLineIngressLosConfig_rsp_t IPHI_GetLineIngressLosConfig_t;
	IPHI_GetLineIngressFleCdRange_rsp_t IPHI_GetLineIngressFleCdRange_t;
	IPHI_GetHostFastRelockMode_rsp_t IPHI_GetHostFastRelockMode_t;
	IPHI_GetHostEgressLanePolarity_rsp_t IPHI_GetHostEgressLanePolarity_t;
	IPHI_SetHostEgressLanePolarity_rsp_t IPHI_SetHostEgressLanePolarity_t;
	IPHI_GetHostHistogram_rsp_t IPHI_GetHostHistogram_t;
	IPHI_RelinkHostEgress_rsp_t IPHI_RelinkHostEgress_t;
	IPHI_GetHostRxStatus_rsp_t IPHI_GetHostRxStatus_t;
	IPHI_GetHostPulseResponse_rsp_t IPHI_GetHostPulseResponse_t;
	IPHI_SetHostFastRelockMode_rsp_t IPHI_SetHostFastRelockMode_t;
	IPHI_GetHostIngressLanePolarity_rsp_t IPHI_GetHostIngressLanePolarity_t;
	IPHI_SetHostIngressLanePolarity_rsp_t IPHI_SetHostIngressLanePolarity_t;
	IPHI_SetHostIngressLaneMute_rsp_t IPHI_SetHostIngressLaneMute_t;
	IPHI_GetHostIngressLaneMute_rsp_t IPHI_GetHostIngressLaneMute_t;
	IPHI_SetHostIngressFilterCoefficients_rsp_t IPHI_SetHostIngressFilterCoefficients_t;
	IPHI_GetHostIngressFilterCoefficients_rsp_t IPHI_GetHostIngressFilterCoefficients_t;
	IPHI_SetZrOhpMsiConfig_rsp_t IPHI_SetZrOhpMsiConfig_t;
	IPHI_GetZrOhpMsiConfig_rsp_t IPHI_GetZrOhpMsiConfig_t;
	IPHI_GetZrOhpMsiAccepted_rsp_t IPHI_GetZrOhpMsiAccepted_t;
	IPHI_GetPcsMlgAlignmentMarkers_rsp_t IPHI_GetPcsMlgAlignmentMarkers_t;
	IPHI_SetPcsMlgAlignmentMarkers_rsp_t IPHI_SetPcsMlgAlignmentMarkers_t;
	IPHI_SetOtnOhpSourceStat_rsp_t IPHI_SetOtnOhpSourceStat_t;
	IPHI_SetOtnOhpSourceBip8_rsp_t IPHI_SetOtnOhpSourceBip8_t;
	IPHI_SetOtnOhpSourceBeiBiae_rsp_t IPHI_SetOtnOhpSourceBeiBiae_t;
	IPHI_SetOtnOhpSourceBdi_rsp_t IPHI_SetOtnOhpSourceBdi_t;
	IPHI_SetOtnOhpSinkFtflAcceptedMask_rsp_t IPHI_SetOtnOhpSinkFtflAcceptedMask_t;
	IPHI_GetOtnOhpSourceStat_rsp_t IPHI_GetOtnOhpSourceStat_t;
	IPHI_GetOtnOhpSourceBip8_rsp_t IPHI_GetOtnOhpSourceBip8_t;
	IPHI_GetOtnOhpSourceBeiBiae_rsp_t IPHI_GetOtnOhpSourceBeiBiae_t;
	IPHI_GetOtnOhpSourceBdi_rsp_t IPHI_GetOtnOhpSourceBdi_t;
	IPHI_GetOtnOhpSinkFtflAcceptedMask_rsp_t IPHI_GetOtnOhpSinkFtflAcceptedMask_t;
	IPHI_SetOtnOhpSourcePt_rsp_t IPHI_SetOtnOhpSourcePt_t;
	IPHI_GetOtnOhpSourcePt_rsp_t IPHI_GetOtnOhpSourcePt_t;
	IPHI_SetOtnOhpSinkDdegThreshold_rsp_t IPHI_SetOtnOhpSinkDdegThreshold_t;
	IPHI_GetOtnOhpSinkDdegThreshold_rsp_t IPHI_GetOtnOhpSinkDdegThreshold_t;
	IPHI_SetOtnOhpSourceFtfl_rsp_t IPHI_SetOtnOhpSourceFtfl_t;
	IPHI_GetOtnOhpSourceFtfl_rsp_t IPHI_GetOtnOhpSourceFtfl_t;
	IPHI_SetOtnOhpLayerReorder_rsp_t IPHI_SetOtnOhpLayerReorder_t;
	IPHI_GetOtnOhpLayerReorder_rsp_t IPHI_GetOtnOhpLayerReorder_t;
	IPHI_SetOtnOhpSinkMode_rsp_t IPHI_SetOtnOhpSinkMode_t;
	IPHI_GetOtnOhpSinkMode_rsp_t IPHI_GetOtnOhpSinkMode_t;
	IPHI_SetOtnOhpDmMode_rsp_t IPHI_SetOtnOhpDmMode_t;
	IPHI_GetOtnOhpDmMode_rsp_t IPHI_GetOtnOhpDmMode_t;
	IPHI_RunOtnOhpDm_rsp_t IPHI_RunOtnOhpDm_t;
	IPHI_SetFlexOOhpSourceMode_rsp_t IPHI_SetFlexOOhpSourceMode_t;
	IPHI_GetFlexOOhpSourceMode_rsp_t IPHI_GetFlexOOhpSourceMode_t;
	IPHI_SetFlexOOhpSinkFieldsExpected_rsp_t IPHI_SetFlexOOhpSinkFieldsExpected_t;
	IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t IPHI_GetFlexOOhpSinkFieldsExpected_t;
	IPHI_SetFlexEOhpSinkFieldsExpected_rsp_t IPHI_SetFlexEOhpSinkFieldsExpected_t;
	IPHI_GetFlexEOhpSinkFieldsExpected_rsp_t IPHI_GetFlexEOhpSinkFieldsExpected_t;
	IPHI_GetFlexEOhpSinkFieldsAccepted_rsp_t IPHI_GetFlexEOhpSinkFieldsAccepted_t;
	IPHI_SetOtnOhpSourceApsChannels_rsp_t IPHI_SetOtnOhpSourceApsChannels_t;
	IPHI_GetOtnOhpSourceApsChannels_rsp_t IPHI_GetOtnOhpSourceApsChannels_t;
	IPHI_SetOtnOhpSourceTti_rsp_t IPHI_SetOtnOhpSourceTti_t;
	IPHI_GetOtnOhpSourceTti_rsp_t IPHI_GetOtnOhpSourceTti_t;
	IPHI_GetOtnOhpSinkTtiAccepted_rsp_t IPHI_GetOtnOhpSinkTtiAccepted_t;
	IPHI_GetOtnOhpSinkTtiExpected_rsp_t IPHI_GetOtnOhpSinkTtiExpected_t;
	IPHI_SetOtnOhpSinkTtiExpected_rsp_t IPHI_SetOtnOhpSinkTtiExpected_t;
	IPHI_GetOtnOhpSinkPtExpected_rsp_t IPHI_GetOtnOhpSinkPtExpected_t;
	IPHI_SetOtnOhpSinkPtExpected_rsp_t IPHI_SetOtnOhpSinkPtExpected_t;
	IPHI_GetOtnOhpSinkPtAccepted_rsp_t IPHI_GetOtnOhpSinkPtAccepted_t;
	IPHI_GetOtnOhpSinkApsChannels_rsp_t IPHI_GetOtnOhpSinkApsChannels_t;
	IPHI_SetOtnOhpSinkMsiExpected_rsp_t IPHI_SetOtnOhpSinkMsiExpected_t;
	IPHI_GetOtnOhpSinkMsiExpected_rsp_t IPHI_GetOtnOhpSinkMsiExpected_t;
	IPHI_GetOtnOhpSinkMsiAccepted_rsp_t IPHI_GetOtnOhpSinkMsiAccepted_t;
	IPHI_SetOtnOhpSourceMsi_rsp_t IPHI_SetOtnOhpSourceMsi_t;
	IPHI_GetOtnOhpSourceMsi_rsp_t IPHI_GetOtnOhpSourceMsi_t;
	IPHI_SetOtnOhpSourceCsf_rsp_t IPHI_SetOtnOhpSourceCsf_t;
	IPHI_GetOtnOhpSourceCsf_rsp_t IPHI_GetOtnOhpSourceCsf_t;
	IPHI_GetOtnOhpSinkFtflAccepted_rsp_t IPHI_GetOtnOhpSinkFtflAccepted_t;
	IPHI_LoadOhaFw_rsp_t IPHI_LoadOhaFw_t;
	IPHI_GetOhaFw_rsp_t IPHI_GetOhaFw_t;
	IPHI_SetOhaFw_rsp_t IPHI_SetOhaFw_t;
	IPHI_GetOhaFwVersion_rsp_t IPHI_GetOhaFwVersion_t;
	IPHI_SetOhaGlobalConfig_rsp_t IPHI_SetOhaGlobalConfig_t;
	IPHI_GetOhaGlobalConfig_rsp_t IPHI_GetOhaGlobalConfig_t;
	IPHI_GetOhaGlobalStatus_rsp_t IPHI_GetOhaGlobalStatus_t;
	IPHI_SetOtnOhaConfig_rsp_t IPHI_SetOtnOhaConfig_t;
	IPHI_GetOtnOhaConfig_rsp_t IPHI_GetOtnOhaConfig_t;
	IPHI_SetFlexeOhaConfig_rsp_t IPHI_SetFlexeOhaConfig_t;
	IPHI_GetFlexeOhaConfig_rsp_t IPHI_GetFlexeOhaConfig_t;
	IPHI_SetFlexoOhaConfig_rsp_t IPHI_SetFlexoOhaConfig_t;
	IPHI_GetFlexoOhaConfig_rsp_t IPHI_GetFlexoOhaConfig_t;
	IPHI_GetCoreOfecTestPatternCheckerStatistics_rsp_t IPHI_GetCoreOfecTestPatternCheckerStatistics_t;
	IPHI_GetCoreOfecTestPatternCheckerConfig_rsp_t IPHI_GetCoreOfecTestPatternCheckerConfig_t;
	IPHI_GetCoreOfecTestPatternGeneratorConfig_rsp_t IPHI_GetCoreOfecTestPatternGeneratorConfig_t;
	IPHI_SetCoreOfecTestPatternCheckerConfig_rsp_t IPHI_SetCoreOfecTestPatternCheckerConfig_t;
	IPHI_SetCoreOfecTestPatternGeneratorConfig_rsp_t IPHI_SetCoreOfecTestPatternGeneratorConfig_t;
	IPHI_GetLineOfecFramedTestPatternCheckerConfig_rsp_t IPHI_GetLineOfecFramedTestPatternCheckerConfig_t;
	IPHI_GetLineOfecFramedTestPatternGeneratorConfig_rsp_t IPHI_GetLineOfecFramedTestPatternGeneratorConfig_t;
	IPHI_SetLineOfecFramedTestPatternCheckerConfig_rsp_t IPHI_SetLineOfecFramedTestPatternCheckerConfig_t;
	IPHI_SetLineOfecFramedTestPatternGeneratorConfig_rsp_t IPHI_SetLineOfecFramedTestPatternGeneratorConfig_t;
	IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t IPHI_GetCoreCfecTestPatternCheckerStatistics_t;
	IPHI_SetPcsTestPatternGeneratorConfig_rsp_t IPHI_SetPcsTestPatternGeneratorConfig_t;
	IPHI_GetPcsTestPatternGeneratorConfig_rsp_t IPHI_GetPcsTestPatternGeneratorConfig_t;
	IPHI_SetPcsTestPatternCheckerConfig_rsp_t IPHI_SetPcsTestPatternCheckerConfig_t;
	IPHI_GetPcsTestPatternCheckerConfig_rsp_t IPHI_GetPcsTestPatternCheckerConfig_t;
	IPHI_GetPcsTestPatternCheckerStatistics_rsp_t IPHI_GetPcsTestPatternCheckerStatistics_t;
	IPHI_SetCoreCfecTestPatternCheckerConfig_rsp_t IPHI_SetCoreCfecTestPatternCheckerConfig_t;
	IPHI_SetCoreCfecTestPatternGeneratorConfig_rsp_t IPHI_SetCoreCfecTestPatternGeneratorConfig_t;
	IPHI_GetCoreCfecTestPatternCheckerConfig_rsp_t IPHI_GetCoreCfecTestPatternCheckerConfig_t;
	IPHI_GetCoreCfecTestPatternGeneratorConfig_rsp_t IPHI_GetCoreCfecTestPatternGeneratorConfig_t;
	IPHI_SetHostUnframedTestPatternGeneratorConfig_rsp_t IPHI_SetHostUnframedTestPatternGeneratorConfig_t;
	IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t IPHI_GetHostUnframedTestPatternGeneratorConfig_t;
	IPHI_SetHostUnframedTestPatternCheckerConfig_rsp_t IPHI_SetHostUnframedTestPatternCheckerConfig_t;
	IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t IPHI_GetHostUnframedTestPatternCheckerConfig_t;
	IPHI_SetOtuServerTestPatternGeneratorConfig_rsp_t IPHI_SetOtuServerTestPatternGeneratorConfig_t;
	IPHI_SetOtuServerTestPatternCheckerConfig_rsp_t IPHI_SetOtuServerTestPatternCheckerConfig_t;
	IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t IPHI_GetOtuServerTestPatternGeneratorConfig_t;
	IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t IPHI_GetOtuServerTestPatternCheckerConfig_t;
	IPHI_SetOtuClientTestPatternGeneratorConfig_rsp_t IPHI_SetOtuClientTestPatternGeneratorConfig_t;
	IPHI_SetOtuClientTestPatternCheckerConfig_rsp_t IPHI_SetOtuClientTestPatternCheckerConfig_t;
	IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t IPHI_GetOtuClientTestPatternGeneratorConfig_t;
	IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t IPHI_GetOtuClientTestPatternCheckerConfig_t;
	IPHI_GetOtuTestPatternCheckerStatistics_rsp_t IPHI_GetOtuTestPatternCheckerStatistics_t;
	IPHI_SetHostUnframedStandardPatternGeneratorConfig_rsp_t IPHI_SetHostUnframedStandardPatternGeneratorConfig_t;
	IPHI_GetHostUnframedStandardPatternGeneratorConfig_rsp_t IPHI_GetHostUnframedStandardPatternGeneratorConfig_t;
	IPHI_SetHostUnframedCustomPatternGeneratorConfig_rsp_t IPHI_SetHostUnframedCustomPatternGeneratorConfig_t;
	IPHI_GetHostUnframedCustomPatternGeneratorConfig_rsp_t IPHI_GetHostUnframedCustomPatternGeneratorConfig_t;
	IPHI_SetHostUnframedCustomPatternCheckerConfig_rsp_t IPHI_SetHostUnframedCustomPatternCheckerConfig_t;
	IPHI_GetHostUnframedCustomPatternCheckerConfig_rsp_t IPHI_GetHostUnframedCustomPatternCheckerConfig_t;
	IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t IPHI_GetHostUnframedTestPatternCheckerStatistics_t;
	IPHI_GetIngressSmInformation_rsp_t IPHI_GetIngressSmInformation_t;
	IPHI_GetFawErrorStatistics_rsp_t IPHI_GetFawErrorStatistics_t;
	IPHI_GetErrorCorrectionStatistics_rsp_t IPHI_GetErrorCorrectionStatistics_t;
	IPHI_GetPcsErrorStatistics_rsp_t IPHI_GetPcsErrorStatistics_t;
	IPHI_GetFawErrorStatisticsOccurrenceInfo_rsp_t IPHI_GetFawErrorStatisticsOccurrenceInfo_t;
	IPHI_GetPcsErrorStatisticsOccurrenceInfo_rsp_t IPHI_GetPcsErrorStatisticsOccurrenceInfo_t;
	IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_rsp_t IPHI_GetErrorCorrectionStatisticsOccurrenceInfo_t;
	IPHI_GetEthernetIdleTrafficTimer_rsp_t IPHI_GetEthernetIdleTrafficTimer_t;
	IPHI_SetEthernetIdleTrafficTimer_rsp_t IPHI_SetEthernetIdleTrafficTimer_t;
	IPHI_GetEthernetBjAmConfig_rsp_t IPHI_GetEthernetBjAmConfig_t;
	IPHI_SetEthernetBjAmConfig_rsp_t IPHI_SetEthernetBjAmConfig_t;
	IPHI_SetEthernetMaxFrameLength_rsp_t IPHI_SetEthernetMaxFrameLength_t;
	IPHI_GetEthernetMaxFrameLength_rsp_t IPHI_GetEthernetMaxFrameLength_t;
	IPHI_GetEthernetCounters_rsp_t IPHI_GetEthernetCounters_t;
	IPHI_ReadEthernetPacketTrap_rsp_t IPHI_ReadEthernetPacketTrap_t;
	IPHI_GetEthernetPacketTrapConfig_rsp_t IPHI_GetEthernetPacketTrapConfig_t;
	IPHI_SetEthernetPacketTrapConfig_rsp_t IPHI_SetEthernetPacketTrapConfig_t;
	IPHI_GetOtnOhpAlarms_rsp_t IPHI_GetOtnOhpAlarms_t;
	IPHI_GetOtnAlarms_rsp_t IPHI_GetOtnAlarms_t;
	IPHI_GetOtnGmpAlarms_rsp_t IPHI_GetOtnGmpAlarms_t;
	IPHI_GetEthernetAlarms_rsp_t IPHI_GetEthernetAlarms_t;
	IPHI_GetFlexOAlarms_rsp_t IPHI_GetFlexOAlarms_t;
	IPHI_GetFlexEAlarms_rsp_t IPHI_GetFlexEAlarms_t;
	IPHI_GetTemperature_rsp_t IPHI_GetTemperature_t;
	IPHI_ReadLinePowerSupply_rsp_t IPHI_ReadLinePowerSupply_t;
	IPHI_ReleaseDiagnosticUnit_rsp_t IPHI_ReleaseDiagnosticUnit_t;
	IPHI_GetDuFcrCapture_rsp_t IPHI_GetDuFcrCapture_t;
	IPHI_GetDuAdcCapture_rsp_t IPHI_GetDuAdcCapture_t;
	IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_rsp_t IPHI_GetLineOpticalChannelMonitorsOccurrenceInfo_t;
	IPHI_SetOpticalMonitorsConfig_rsp_t IPHI_SetOpticalMonitorsConfig_t;
	IPHI_GetLineOpticalChannelMonitorsAll_rsp_t IPHI_GetLineOpticalChannelMonitorsAll_t;
	IPHI_GetLineOpticalChannelMonitorsItem_rsp_t IPHI_GetLineOpticalChannelMonitorsItem_t;
	IPHI_ControlAvs_rsp_t IPHI_ControlAvs_t;
	IPHI_SetMonitorClocks_rsp_t IPHI_SetMonitorClocks_t;
	IPHI_GetMonitorClocks_rsp_t IPHI_GetMonitorClocks_t;
} DenebApi_rsp_t;

} /* namespace iphi::dsp::deneb */
} /* namespace iphi::dsp */
} /* namespace iphi */