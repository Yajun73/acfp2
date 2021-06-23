<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview</title>
	<style type="text/css">
		.panel-heading{
			font-size: 11px;
		}

		td{
			font-size: 10px;
		}
	</style>
</head>

<?php
$global_alarm_summary = 
[
	['0xB018','1','RO','15','GLB_ALRM Assertion Status'],
	['0xB018','1','RO','14','Host Lane Fault and Status Summary'],
	['0xB018','1','RO','13','Network Lane Fault and Status Summary'],
	['0xB018','1','RO','12','Network Lane Alarm and Warning 1 Summary'],
	['0xB018','1','RO','11','Module Alarm and Warning 2 Summary'],
	['0xB018','1','RO','10','Module Alarm and Warning 1 Summary'],
	['0xB018','1','RO','9','Module Fault Summary'],
	['0xB018','1','RO','8','Module General Status Summary'],
	['0xB018','1','RO','7','Module State Summary'],
	['0xB018','1','RO','6','Network Lane Alarm1 and Warning 2 Summary'],
	['0xB018','1','RO','5','Network/Host Alarm Status Summary'],
	['0xB018','1','RO','4','Module Extended Functions Status Summary'],
	['0xB018','1','RO','3','Vendor Specific FAWS'],
	// ['0xB018','1','RO','2','Reserved'],
	// ['0xB018','1','RO','1','Reserved'],
	['0xB018','1','RO','0','Soft GLB ALRM Test Status']
];

$module_general_status_enable = 
[
	['0xB029','1','RW','15','GLB ALRM Master Enable'],
	// ['0xB029','1','RO','14','Reserved'],
	['0xB029','1','RW','13','HW Interlock Enable'],
	// ['0xB029','1','RO','12','Reserved'],
	// ['0xB029','1','RO','11','Reserved'],
	['0xB029','1','RW','10','Loss of REFCLK Input Enable'],
	['0xB029','1','RW','9','TX_JITTER_PLL_LOL Enable'],
	['0xB029','1','RW','8','TX_CMU_LOL Enable'],
	['0xB029','1','RW','7','TX_LOSF Enable'],
	['0xB029','1','RW','6','TX_HOST_LOL Enable'],
	['0xB029','1','RW','5','RX_LOS Enable'],
	['0xB029','1','RW','4','RX_NETWORK_LOL Enable'],
	['0xB029','1','RW','3','Out of Alignment Enable'],
	['0xB029','1','RW','2','Performance Monitor Interval Complete Enable'],
	// ['0xB029','1','RO','1','Reserved'],
	// ['0xB029','1','RO','0','Reserved']
];

$module_alarm_and_warnings_1_enable = 
[
	// ['0xB02B','1','RO','15','Reserved'],
	// ['0xB02B','1','RO','14','Reserved'],
	// ['0xB02B','1','RO','13','Reserved'],
	// ['0xB02B','1','RO','12','Reserved'],
	['0xB02B','1','RW','11','Mod Temp Hi Alarm Enable'],
	['0xB02B','1','RW','10','Mod Temp Hi Warning Enable'],
	['0xB02B','1','RW','9','Mod Temp Low Warning Enable'],
	['0xB02B','1','RW','8','Mod Temp Low Alarm Enable'],
	['0xB02B','1','RW','7','Mod Vcc High Alarm Enable'],
	['0xB02B','1','RW','6','Mod Vcc High Warning Enable'],
	['0xB02B','1','RW','5','Mod Vcc Low Warning Enable'],
	['0xB02B','1','RW','4','Mod Vcc Low Alarm Enable'],
	['0xB02B','1','RW','3','Mod SOA Bias High Alarm Enable'],
	['0xB02B','1','RW','2','Mod SOA Bias High Warning Enable'],
	['0xB02B','1','RW','1','Mod SOA Bias Low Warning Enable'],
	['0xB02B','1','RW','0','Mod SOA Bias Low Alarm Enable']
];

$network_lane_alarm_and_warning_1_summary = 
[
	['0xB019','1','RO','15','Lane n Alarm and Warning 15 Summary'],
	['0xB019','1','RO','14','Lane n Alarm and Warning 14 Summary'],
	['0xB019','1','RO','13','Lane n Alarm and Warning 13 Summary'],
	['0xB019','1','RO','12','Lane n Alarm and Warning 12 Summary'],
	['0xB019','1','RO','11','Lane n Alarm and Warning 11 Summary'],
	['0xB019','1','RO','10','Lane n Alarm and Warning 10 Summary'],
	['0xB019','1','RO','9','Lane n Alarm and Warning 9 Summary'],
	['0xB019','1','RO','8','Lane n Alarm and Warning 8 Summary'],
	['0xB019','1','RO','7','Lane n Alarm and Warning 7 Summary'],
	['0xB019','1','RO','6','Lane n Alarm and Warning 6 Summary'],
	['0xB019','1','RO','5','Lane n Alarm and Warning 5 Summary'],
	['0xB019','1','RO','4','Lane n Alarm and Warning 4 Summary'],
	['0xB019','1','RO','3','Lane n Alarm and Warning 3 Summary'],
	['0xB019','1','RO','2','Lane n Alarm and Warning 2 Summary'],
	['0xB019','1','RO','1','Lane n Alarm and Warning 1 Summary'],
	['0xB019','1','RO','0','Lane 0 Alarm and Warning 0 Summary']
];

$network_lane_fault_and_status_summary = 
[
	['0xB01A','1','RO','15','Lane 15 Fault and Status Summary'],
	['0xB01A','1','RO','14','Lane 14 Fault and Status Summary'],
	['0xB01A','1','RO','13','Lane 13 Fault and Status Summary'],
	['0xB01A','1','RO','12','Lane 12 Fault and Status Summary'],
	['0xB01A','1','RO','11','Lane 11 Fault and Status Summary'],
	['0xB01A','1','RO','10','Lane 10 Fault and Status Summary'],
	['0xB01A','1','RO','9','Lane 9 Fault and Status Summary'],
	['0xB01A','1','RO','8','Lane 8 Fault and Status Summary'],
	['0xB01A','1','RO','7','Lane 7 Fault and Status Summary'],
	['0xB01A','1','RO','6','Lane 6 Fault and Status Summary'],
	['0xB01A','1','RO','5','Lane 5 Fault and Status Summary'],
	['0xB01A','1','RO','4','Lane 4 Fault and Status Summary'],
	['0xB01A','1','RO','3','Lane 3 Fault and Status Summary'],
	['0xB01A','1','RO','2','Lane 2 Fault and Status Summary'],
	['0xB01A','1','RO','1','Lane 1 Fault and Status Summary'],
	['0xB01A','1','RO','0','Lane 0 Fault and Status Summary']
];


$host_lane_fault_and_status_summary = 
[
	['0xB01B','1','RO','15','Lane 15 Fault and Status Summary'],
	['0xB01B','1','RO','14','Lane 14 Fault and Status Summary'],
	['0xB01B','1','RO','13','Lane 13 Fault and Status Summary'],
	['0xB01B','1','RO','12','Lane 12 Fault and Status Summary'],
	['0xB01B','1','RO','11','Lane 11 Fault and Status Summary'],
	['0xB01B','1','RO','10','Lane 10 Fault and Status Summary'],
	['0xB01B','1','RO','9','Lane 9 Fault and Status Summary'],
	['0xB01B','1','RO','8','Lane 8 Fault and Status Summary'],
	['0xB01B','1','RO','7','Lane 7 Fault and Status Summary'],
	['0xB01B','1','RO','6','Lane 6 Fault and Status Summary'],
	['0xB01B','1','RO','5','Lane 5 Fault and Status Summary'],
	['0xB01B','1','RO','4','Lane 4 Fault and Status Summary'],
	['0xB01B','1','RO','3','Lane 3 Fault and Status Summary'],
	['0xB01B','1','RO','2','Lane 2 Fault and Status Summary'],
	['0xB01B','1','RO','1','Lane 1 Fault and Status Summary'],
	['0xB01B','1','RO','0','Lane 0 Fault and Status Summary']
];


$module_fault_status_enable = 
[
	// ['0xB02A','1','RO','15','Reserved'],
	// ['0xB02A','1','RO','14','Reserved'],
	// ['0xB02A','1','RO','13','Reserved'],
	// ['0xB02A','1','RO','12','Reserved'],
	// ['0xB02A','1','RO','11','Reserved'],
	// ['0xB02A','1','RO','10','Reserved'],
	// ['0xB02A','1','RO','9','Reserved'],
	['0xB02A','1','RW','8','Module Thermal Shutdown Fault Latch Enable'],
	// ['0xB02A','1','RO','7','Reserved'],
	['0xB02A','1','RW','6','PLD or Flash Initialization Fault Enable'],
	['0xB02A','1','RW','5','Power Supply Fault Enable'],
	// ['0xB02A','1','RO','4','Reserved'],
	// ['0xB02A','1','RO','3','Reserved'],
	// ['0xB02A','1','RO','2','Reserved'],
	['0xB02A','1','RW','1','Checksum Fault Enable'],
	// ['0xB02A','1','RO','0','Reserved']
];

$module_general_control = 
[
	['0xB010','1','RW','15','Soft Module Reset'],
	['0xB010','1','RW','14','Soft Module Low Power'],
	['0xB010','1','RW','13','Soft TX Disable'],
	['0xB010','1','RW','12','Soft PRG_CNTL3 Control'],
	['0xB010','1','RW','11','Soft PRG_CNTL2 Control'],
	['0xB010','1','RW','10','Soft PRG_CNTL1 Control'],
	['0xB010','1','RW','9','Soft GLB_ALRM Test'],
	['0xB010','1','RW','8','Processor Reset'],
	// ['0xB010','1','RO','7','Reserved'],
	// ['0xB010','1','RO','6','Reserved'],
	['0xB010','1','RO','5','TX_DIS Pin State'],
	['0xB010','1','RO','4','MOD_LOPWR Pin State'],
	['0xB010','1','RO','3','PRG_CNTL3 Pin State'],
	['0xB010','1','RO','2','PRG_CNTL2 Pin State'],
	['0xB010','1','RO','1','PRG_CNTL1 Pin State'],
	// ['0xB010','1','RO','0','Reserved']
];

$module_state_enable = 
[
	// ['0xB028','1','RO','15','Reserved'],
	// ['0xB028','1','RO','14','Reserved'],
	// ['0xB028','1','RO','13','Reserved'],
	// ['0xB028','1','RO','12','Reserved'],
	// ['0xB028','1','RO','11','Reserved'],
	// ['0xB028','1','RO','10','Reserved'],
	// ['0xB028','1','RO','9','Reserved'],
	['0xB028','1','RW','8','High-Power-down State Enable'],
	['0xB028','1','RW','7','TX-Turn-off State Enable'],
	['0xB028','1','RW','6','Fault State Enable'],
	['0xB028','1','RW','5','Ready State Enable'],
	['0xB028','1','RW','4','TX-Turn-on State Enable'],
	['0xB028','1','RW','3','TX-Off State Enable'],
	['0xB028','1','RW','2','High-Power-up State Enable'],
	['0xB028','1','RW','1','Low-Power State Enable'],
	['0xB028','1','RW','0','Initialize State Enable']
];


$module_alarm_and_warning_2_enable = 
[
	// ['0xB02C','1','RO','15','Reserved'],
	// ['0xB02C','1','RO','14','Reserved'],
	// ['0xB02C','1','RO','13','Reserved'],
	// ['0xB02C','1','RO','12','Reserved'],
	// ['0xB02C','1','RO','11','Reserved'],
	// ['0xB02C','1','RO','10','Reserved'],
	// ['0xB02C','1','RO','9','Reserved'],
	// ['0xB02C','1','RO','8','Reserved'],
	['0xB02C','1','RW','7','ModAux1HighAlarmEnable'],
	['0xB02C','1','RW','6','ModAux1HighWarningEnable'],
	['0xB02C','1','RW','5','ModAux1LowWarningEnable'],
	['0xB02C','1','RW','4','ModAux1LowAlarmEnable'],
	['0xB02C','1','RW','3','ModAux2HighAlarmEnable'],
	['0xB02C','1','RW','2','ModAux2HighWarningEnable'],
	['0xB02C','1','RW','1','ModAux2LowWarningEnable'],
	['0xB02C','1','RW','0','ModAux2LowAlarmEnable']
];

//Network Lane 0 Alarm and Warning 1 Enable
$network_lane_0_alarm_an_warning_1_enable = 
[
	['0xB1E0','1','RW','15','BiasHighAlarmEnable'],
	['0xB1E0','1','RW','14','BiasHighWarningEnable'],
	['0xB1E0','1','RW','13','BiasLowWarningEnable'],
	['0xB1E0','1','RW','12','BiasLowAlarmEnable'],
	['0xB1E0','1','RW','11','TXPowerHighAlarmEnable'],
	['0xB1E0','1','RW','10','TXPowerHighWarningEnable'],
	['0xB1E0','1','RW','9','TXPowerLowWarningEnable'],
	['0xB1E0','1','RW','8','TXPowerLowAlarmEnable'],
	['0xB1E0','1','RW','7','LaserTemperatureHighAlarmEnable'],
	['0xB1E0','1','RW','6','LaserTemperatureHighWarningEnable'],
	['0xB1E0','1','RW','5','LaserTemperatureLowWarningEnable'],
	['0xB1E0','1','RW','4','LaserTemperatureLowAlarmEnable'],
	['0xB1E0','1','RW','3','RXPowerHighAlarmEnable'],
	['0xB1E0','1','RW','2','RXPowerHighWarningEnable'],
	['0xB1E0','1','RW','1','RXPowerLowWarningEnable'],
	['0xB1E0','1','RW','0','RXPowerLowAlarmEnable']
];

//Network Lane 0 Alarm and Warning 2 Enable
$network_lane_0_alarm_and_warning_2_enable = 
[
	['0xB1F0','1','RW','15','RxLaserBiasCurrentHighAlarmEnable'],
	['0xB1F0','1','RW','14','RxLaserBiasCurrentHighWarningEnable'],
	['0xB1F0','1','RW','13','RxLaserBiasCurrentLowWarningEnable'],
	['0xB1F0','1','RW','12','RxLaserBiasCurrentLowAlarmEnable'],
	['0xB1F0','1','RW','11','RxLaserOutputHighAlarmEnable'],
	['0xB1F0','1','RW','10','RxLaserOutputHighWarningEnable'],
	['0xB1F0','1','RW','9','RxLaserOutputLowWarningEnable'],
	['0xB1F0','1','RW','8','RxLaserOutputLowAlarmEnable'],
	['0xB1F0','1','RW','7','RxLaserTempHighAlarmEnable'],
	['0xB1F0','1','RW','6','RxLaserTempHighWarningEnable'],
	['0xB1F0','1','RW','5','RxLaserTempLowWarningEnable'],
	['0xB1F0','1','RW','4','RxLaserTempLowAlarmEnable'],
	['0xB1F0','1','RW','3','TxModulatorBiasHighAlarmEnable'],
	['0xB1F0','1','RW','2','TxModulatorBiasHighWarningEnable'],
	['0xB1F0','1','RW','1','TxModulatorBiasLowWarningEnable'],
	['0xB1F0','1','RW','0','TxModulatorBiasLowAlarmEnable']
];


//Network Lane 0 Fault and Status Enable
$network_lane_0_fault_and_status_enable = 
[
	['0xB200','1','RW','15','LaneTECFaultEnable'],
	['0xB200','1','RW','14','LaneWavelengthUnlockedFaultEnable'],
	['0xB200','1','RW','13','LaneAPDPowerSupplyFaultEnable'],
	// ['0xB200','1','RO','12','Reserved'],
	// ['0xB200','1','RO','11','Reserved'],
	// ['0xB200','1','RO','10','Reserved'],
	// ['0xB200','1','RO','9','Reserved'],
	// ['0xB200','1','RO','8','Reserved'],
	['0xB200','1','RW','7','LaneTX_LOSFEnable'],
	['0xB200','1','RW','6','LaneTX_LOLEnable'],
	// ['0xB200','1','RO','5','Reserved'],
	['0xB200','1','RW','4','LaneRX_LOSEnable'],
	['0xB200','1','RW','3','LaneRX_LOLEnable'],
	['0xB200','1','RW','2','LaneRXFIFOStatusEnable'],
	['0xB200','1','RW','1','LaneRxTECFaultEnable'],
	// ['0xB200','1','RO','0','Reserved']
];


//Host Lane m Fault and Status Enable
$host_lane_0_fault_and_status_enable = 
[
	['0xB620','','RW','1','Lane TX FIFO Error Enable'],
	['0xB620','','RW','0','TX_HOST_LOL Enable']
];

$host_lane_1_fault_and_status_enable = 
[
	['0xB621','','RW','1','Lane TX FIFO Error Enable'],
	['0xB621','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_2_fault_and_status_enable = 
[
	['0xB622','','RW','1','Lane TX FIFO Error Enable'],
	['0xB622','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_3_fault_and_status_enable = 
[
	['0xB623','','RW','1','Lane TX FIFO Error Enable'],
	['0xB623','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_4_fault_and_status_enable = 
[
	['0xB624','','RW','1','Lane TX FIFO Error Enable'],
	['0xB624','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_5_fault_and_status_enable = 
[
	['0xB625','','RW','1','Lane TX FIFO Error Enable'],
	['0xB625','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_6_fault_and_status_enable = 
[
	['0xB626','','RW','1','Lane TX FIFO Error Enable'],
	['0xB626','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_7_fault_and_status_enable = 
[
	['0xB627','','RW','1','Lane TX FIFO Error Enable'],
	['0xB627','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_8_fault_and_status_enable = 
[
	['0xB628','','RW','1','Lane TX FIFO Error Enable'],
	['0xB628','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_9_fault_and_status_enable = 
[
	['0xB629','','RW','1','Lane TX FIFO Error Enable'],
	['0xB629','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_10_fault_and_status_enable = 
[
	['0xB62A','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62A','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_11_fault_and_status_enable = 
[
	['0xB62B','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62B','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_12_fault_and_status_enable = 
[
	['0xB62C','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62C','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_13_fault_and_status_enable = 
[
	['0xB62D','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62D','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_14_fault_and_status_enable = 
[
	['0xB62E','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62E','','RW','0','TX_HOST_LOL Enable']
];
$host_lane_15_fault_and_status_enable = 
[
	['0xB62F','','RW','1','Lane TX FIFO Error Enable'],
	['0xB62F','','RW','0','TX_HOST_LOL Enable']
];

?>
<body>

	<?php include 'menu.php' ?>

<!-- 	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>  -->

	<div class="row">
	
	<div class="col-md-12" style="padding-bottom: 10px;">
		<a name="top">
		<div class="col-md-9 container-fluid">
			<a class="label label-info" href="#B018">B018</a></span>
			<a class="label label-info" href="#B010">B010</a>
			<a class="label label-info" href="#B019">B019</a>
			<a class="label label-info" href="#B01A">B01A</a>
			<a class="label label-info" href="#B01B">B01B</a>
			<a class="label label-info" href="#B028">B028/B022/B016</a>
			<a class="label label-info" href="#B029">B029/B023/B01D</a>
			<a class="label label-info" href="#B02A">B02A/B024/B01E</a>
			<a class="label label-info" href="#B02B">B02B/B025/B01F</a>
			<a class="label label-info" href="#B02C">B02C/B026/B020</a>
			<a class="label label-info" href="#B1E0">B1E0/B1B0/B180</a>
			<a class="label label-info" href="#B1F0">B1F0/B1C0/B190</a>
			<a class="label label-info" href="#B200">B200/B1D0/B1A0</a>

			<a class="label label-info" href="#B620">B620/B610/B600</a>
			<a class="label label-info" href="#B621">B621/B611/B601</a>
			<a class="label label-info" href="#B622">B622/B612/B602</a>
			<a class="label label-info" href="#B623">B623/B613/B603</a>
			<a class="label label-info" href="#B624">B624/B614/B604</a>
			<a class="label label-info" href="#B625">B625/B615/B605</a>
			<a class="label label-info" href="#B626">B626/B616/B606</a>
			<a class="label label-info" href="#B627">B627/B617/B607</a>
			<a class="label label-info" href="#B628">B628/B618/B608</a>
			<a class="label label-info" href="#B629">B629/B619/B609</a>
			<a class="label label-info" href="#B62A">B62A/B61A/B60A</a>
			<a class="label label-info" href="#B62B">B62B/B61B/B60B</a>
			<a class="label label-info" href="#B62C">B62C/B61C/B60C</a>
			<a class="label label-info" href="#B62D">B62D/B61D/B60D</a>
			<a class="label label-info" href="#B62E">B62E/B61E/B60E</a>
			<a class="label label-info" href="#B62F">B62F/B61F/B60F</a>
		</div>

		<div class="col-md-3">
			<i class='glyphicon glyphicon-stop status_green'></i>&nbsp;deassert
			&nbsp;&nbsp;
			<i class='glyphicon glyphicon-stop status_red'></i>&nbsp;assert
			&nbsp;&nbsp;
			<a class="btn btn-success btn-sm pull-right" id="update_all">Update All</a>
		</div>
		</a>
	</div>
	</div>

<div class="row">
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B010"  href="#B010" id="btn_b010_get">Module General Control (B010)</a>
		  	
		  </div>

			<table class="table table-condensed">
			<?php 
				foreach ($module_general_control as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb_b010_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb_b010_<?= $row[3] ?>" onclick="cb_evt('0xB010', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
						<?php  if(trim($row[4]) == 'Reserved') { ?>
							<i class='glyphicon glyphicon-stop status_gray'></i>
						<?php } else { ?>
							<i id="class_b010_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>

			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B018"  href="#" id="btn_b018_get">Global Alarm Summary (B018)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($global_alarm_summary as $row) {
			?>
			<tr>
				<td width="3%">
					<input id="cb1" class="my_checkbox1" type="checkbox" hidden>
				</td>
				<td width="15%">
					<?php  if(trim($row[4]) == 'Reserved') { ?>
						<i class='glyphicon glyphicon-stop status_gray'></i>
					<?php } else { ?>
						<i id="class_b018_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B019"  href="#B019" id="btn_b019_get">Network Lane Alarm and Warning 1 Summary (B019)</a>
		  	
		  </div>

			<table class="table table-condensed">
			<?php 
				foreach ($network_lane_alarm_and_warning_1_summary as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb1" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb1" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
						<?php  if(trim($row[4]) == 'Reserved') { ?>
							<i class='glyphicon glyphicon-stop status_gray'></i>
						<?php } else { ?>
							<i id="class_b019_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>
			<?php } ?>

			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B01A"  href="#B01A" id="btn_b01a_get">Network Lane Fault and Status Summary (B01A)</a>
		  	
		  </div>

			<table class="table table-condensed">
			<?php 
				foreach ($network_lane_fault_and_status_summary as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb1" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb1" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
						<?php  if(trim($row[4]) == 'Reserved') { ?>
							<i class='glyphicon glyphicon-stop status_gray'></i>
						<?php } else { ?>
							<i id="class_b01a_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>
			<?php } ?>
			</table>	
		</div>
</div>

</div>


<div class="row">
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B01B"  href="#B01B" id="btn_b01b_get">Host Lane Fault and Status Summary (B01B)</a>
		  	
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_fault_and_status_summary as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb1" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb1" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
						<?php  if(trim($row[4]) == 'Reserved') { ?>
							<i class='glyphicon glyphicon-stop status_gray'></i>
						<?php } else { ?>
							<i id="class_b01b_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>
			<?php } ?>

			</table>	
		</div>
</div>
<div class="col-md-3">
		      <div class="panel panel-default">
		   <div class="panel-heading">
		  	<a name="B028"  href="#B028" id="btn_b028_get">Module State (B028/22/16)</a>
		  	
		   </div>

			<table class="table table-condensed">
			<?php 
				foreach ($module_state_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb_b028_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb_b028_<?= $row[3] ?>" onclick="cb_evt('0xB028', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
					<?php  if(trim($row[4]) == 'Reserved') { ?>
						<i class='glyphicon glyphicon-stop status_gray'></i>
						<i class='glyphicon glyphicon-stop status_gray'></i>
					<?php } else { ?>
						<i id="class_b022_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<i id="class_b016_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>
			<?php } ?>

			</table>	
		  </div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B029" href="#B029" id="btn_b029_get" >Module General Status (B029/23/1D) </a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($module_general_status_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b029_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b029_<?= $row[3] ?>" onclick="cb_evt('0xB029', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b023_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b01d_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B02A"  href="#B02A" id="btn_b02a_get">Module Fault Status (B02A/24/1E)</a>
		  	
		  </div>

			<table class="table table-condensed">
			<?php 
				foreach ($module_fault_status_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
				<tr>
					<td width="3%">
						<?php 
							if($row[2] == 'RO') {
						?>
						<input id="cb_b02a_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
						<?php } else { ?>
						<input id="cb_b02a_<?= $row[3] ?>" onclick="cb_evt('0xB02A', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
						<?php } ?>
					</td>
					<td width="15%">
					<?php  if(trim($row[4]) == 'Reserved') { ?>
						<i class='glyphicon glyphicon-stop status_gray'></i>
						<i class='glyphicon glyphicon-stop status_gray'></i>
					<?php } else { ?>
						<i id="class_b024_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<i id="class_b01e_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<?php } ?>
					</td>
					<td class="td_txt">
						<?= $row[4] ?>
					</td>
				</tr>
			<?php } ?>

			</table>	
		</div>
</div>
</div>


<div class="row">
<div class="col-md-3">
	  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B02B"  href="#B02B" id="btn_b02b_get">Module General Status (B02B/25/1F)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($module_alarm_and_warnings_1_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b02b_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b02b_<?= $row[3] ?>" onclick="cb_evt('0xB02b', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
					<?php  if(trim($row[4]) == 'Reserved') { ?>
						<i class='glyphicon glyphicon-stop status_gray'></i>
						<i class='glyphicon glyphicon-stop status_gray'></i>
					<?php } else { ?>
						<i id="class_b025_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
						<i id="class_b01f_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>

</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B02C" href="#B02C" id="btn_b02c_get" >Module Alarms and Warnings 2 (B02C/26/20)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($module_alarm_and_warning_2_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b02c_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b02c_<?= $row[3] ?>" onclick="cb_evt('0xB02C', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b026_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b020_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B1E0" href="#B1E0" id="btn_b1e0_get" >Network Lane 0 Alarm and Warning 1 (B1E0/B0/80)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($network_lane_0_alarm_an_warning_1_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b1e0_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b1e0_<?= $row[3] ?>" onclick="cb_evt('0xB1E0', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b1b0_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b180_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B1F0" href="#B1F0" id="btn_b1f0_get" >Network Lane 0 Alarm and Warning 2 (B1F0/C0/90)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($network_lane_0_alarm_and_warning_2_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b1f0_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b1f0_<?= $row[3] ?>" onclick="cb_evt('0xB1F0', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b1c0_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b190_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
</div>



<div class="row">
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B200" href="#B200" id="btn_b200_get" >Network Lane 0 Fault and Status (B200/B1D0/B1A0)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($network_lane_0_fault_and_status_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b200_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b200_<?= $row[3] ?>" onclick="cb_evt('0xB200', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b1d0_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b1a0_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		  	<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B620" href="#B620" id="btn_b620_get" >Host Lane 0 Fault and Status (B620/B610/B600)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_0_fault_and_status_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>

			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b620_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b620_<?= $row[3] ?>" onclick="cb_evt('0xB620', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b610_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b600_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B621" href="#B621" id="btn_b621_get">Host Lane 1 Fault and Status (B621/B611/B601)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_1_fault_and_status_enable as $row) {
					//if( trim($row[4]) == 'Reserved' ) continue;
			?>

			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b621_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b621_<?= $row[3] ?>" onclick="cb_evt('0xB621', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b611_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b601_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>
<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B622" href="#B622" id="btn_b622_get">Host Lane 2 Fault and Status (B622/B612/B602)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_2_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b622_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b622_<?= $row[3] ?>" onclick="cb_evt('0xB622', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b612_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b602_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B623" href="#B623" id="btn_b623_get">Host Lane 3 Fault and Status (B623/B613/B603)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_3_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b623_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b623_<?= $row[3] ?>" onclick="cb_evt('0xB623', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b613_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b603_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B624" href="#B624" id="btn_b624_get">Host Lane 4 Fault and Status (B624/B614/B604)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_4_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b624_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b624_<?= $row[3] ?>" onclick="cb_evt('0xB624', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b614_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b604_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>


<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B625" href="#B625" id="btn_b625_get">Host Lane 5 Fault and Status (B625/B615/B605)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_5_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b625_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b625_<?= $row[3] ?>" onclick="cb_evt('0xB625', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b615_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b605_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B626" href="#B626" id="btn_b626_get">Host Lane 6 Fault and Status (B626/B616/B606)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_6_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b626_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b626_<?= $row[3] ?>" onclick="cb_evt('0xB626', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b616_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b606_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B627" href="#B627" id="btn_b627_get">Host Lane 7 Fault and Status (B627/B617/B607)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_7_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b627_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b627_<?= $row[3] ?>" onclick="cb_evt('0xB627', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b617_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b607_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B628" href="#B628" id="btn_b628_get">Host Lane 8 Fault and Status (B628/B618/B608)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_8_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b628_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b628_<?= $row[3] ?>" onclick="cb_evt('0xB628', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b618_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b608_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B629" href="#B629" id="btn_b629_get">Host Lane 9 Fault and Status (B629/B619/B609)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_9_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b629_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b629_<?= $row[3] ?>" onclick="cb_evt('0xB629', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b619_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b609_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62A" href="#B62A" id="btn_b62a_get">Host Lane 10 Fault and Status (B62A/B61A/B60A)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_10_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62a_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62a_<?= $row[3] ?>" onclick="cb_evt('0xB62a', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61a_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60a_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>


<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62B" href="#B62B" id="btn_b62b_get">Host Lane 11 Fault and Status (B62B/B61B/B60B)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_11_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62b_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62b_<?= $row[3] ?>" onclick="cb_evt('0xB62b', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61b_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60b_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62C" href="#B62C" id="btn_b62c_get">Host Lane 12 Fault and Status (B62C/B61C/B60C)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_12_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62c_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62c_<?= $row[3] ?>" onclick="cb_evt('0xB62c', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61c_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60c_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62D" href="#B62D" id="btn_b62d_get">Host Lane 13 Fault and Status (B62D/B61D/B60D)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_13_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62d_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62d_<?= $row[3] ?>" onclick="cb_evt('0xB62d', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61d_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60d_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62E" href="#B62E" id="btn_b62e_get">Host Lane 14 Fault and Status (B62E/B61E/B60E)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_14_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62e_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62e_<?= $row[3] ?>" onclick="cb_evt('0xB62e', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61e_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60e_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

<div class="col-md-3">
		<div class="panel panel-default">
		  <div class="panel-heading">
		  	<a name="B62F" href="#B62F" id="btn_b62f_get">Host Lane 15 Fault and Status (B62F/B61F/B60F)</a>
		  </div>
			<table class="table table-condensed">
			<?php 
				foreach ($host_lane_15_fault_and_status_enable as $row) {
			?>
			<tr>
				<td width="3%">
					<?php 
						if($row[2] == 'RO') {
					?>
					<input id="cb_b62f_<?= $row[3] ?>" class="my_checkbox1" type="checkbox" hidden>
					<?php } else { ?>
					<input id="cb_b62f_<?= $row[3] ?>" onclick="cb_evt('0xB62f', '<?php echo $row[3]; ?>')" class="my_checkbox1" type="checkbox">
					<?php } ?>
				</td>
				<td width="15%">
				<?php  if(trim($row[4]) == 'Reserved') { ?>
					<i class='glyphicon glyphicon-stop status_gray'></i>
					<i class='glyphicon glyphicon-stop status_gray'></i>
				<?php } else { ?>
					<i id="class_b61f_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
					<i id="class_b60f_<?= $row[3] ?>" class='glyphicon glyphicon-stop'></i>
				<?php } ?>
				</td>
				<td class="td_txt">
					<?= $row[4] ?>
				</td>
			</tr>
			<?php } ?>
			</table>	
		</div>
</div>

</div>
<!-- ***************************************** -->

	<br><br>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
	

		function check_connect_status()
		{
			$("#info_bar").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text").html("Please check COM port connectivity ...");
					$("#info_bar").show();
				}

			});
		}

		function cb_evt(reg,idx)
		{
			var prefix = reg.substr(2, 4).toLowerCase();
			if ($("#cb_"+ prefix + "_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_reg.php?opt=set_reg",
			{
				reg:reg,
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
			});
		}
		

		function get_reg()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB029"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b029_" + index).attr("checked", true);
					else
						$("#cb_b029_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB023"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						//$("#abc_" + index).html(value);
						if(value == 1)
							$("#class_b023_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b023_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01D"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							//$("#abc_" + index).html(value);
							if(value == 1)
								$("#class_b01d_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01d_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
			//alert('get b029 ...');
		}

		function get_reg1()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB018"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					//$("#abc_" + index).html(value);
					if(value == 1)
						$("#class_b018_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b018_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg2()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB02b"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b02b_" + index).attr("checked", true);
					else
						$("#cb_b02b_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB025"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b025_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b025_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01F"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b01f_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01f_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		function get_reg3()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB019"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b019_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b019_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg4()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01A"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b01a_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b01a_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg5()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01B"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b01b_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b01b_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg6()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB02A"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b02a_" + index).attr("checked", true);
					else
						$("#cb_b02a_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB024"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b024_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b024_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01E"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b01e_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01e_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		
		function get_reg7()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB010"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b010_" + index).attr("checked", true);
					else
						$("#cb_b010_" + index).attr("checked", false);
				});

				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b010_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b010_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg8()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB028"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b028_" + index).attr("checked", true);
					else
						$("#cb_b028_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB022"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b022_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b022_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB016"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b016_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b016_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}


		function get_reg9()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB02C"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b02c_" + index).attr("checked", true);
					else
						$("#cb_b02c_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB026"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b026_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b026_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB020"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b020_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b020_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		function get_reg10()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1E0"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b1e0_" + index).attr("checked", true);
					else
						$("#cb_b1e0_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1B0"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b1b0_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b1b0_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB180"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b180_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b180_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//[0xB1F0,0xB1C0,0xB190]
		function get_reg11()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1F0"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b1f0_" + index).attr("checked", true);
					else
						$("#cb_b1f0_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1C0"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b1c0_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b1c0_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB190"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b190_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b190_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}


		//0xB200,0xB1D0,0xB1A0
		function get_reg12()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB200"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b200_" + index).attr("checked", true);
					else
						$("#cb_b200_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1D0"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b1d0_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b1d0_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB1A0"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b1a0_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b1a0_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}


		//0xB620,0xB610,0xB600
		function get_reg13()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB620"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b620_" + index).attr("checked", true);
					else
						$("#cb_b620_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB610"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b610_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b610_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB600"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b600_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b600_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB621,0xB611,0xB601
		function get_reg14()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB621"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b621_" + index).attr("checked", true);
					else
						$("#cb_b621_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB611"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b611_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b611_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB601"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b601_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b601_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB622,0xB612,0xB602
		function get_reg15()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB622"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b622_" + index).attr("checked", true);
					else
						$("#cb_b622_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB612"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b612_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b612_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB602"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b602_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b602_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB623,0xB613,0xB603
		function get_reg16()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB623"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b623_" + index).attr("checked", true);
					else
						$("#cb_b623_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB613"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b613_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b613_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB603"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b603_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b603_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB624,0xB614,0xB604
		function get_reg17()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB624"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b624_" + index).attr("checked", true);
					else
						$("#cb_b624_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB614"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b614_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b614_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB604"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b604_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b604_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB625,0xB615,0xB605
		function get_reg18()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB625"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b625_" + index).attr("checked", true);
					else
						$("#cb_b625_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB615"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b615_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b615_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB605"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b605_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b605_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB626,0xB616,0xB606
		function get_reg19()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB626"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b626_" + index).attr("checked", true);
					else
						$("#cb_b626_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB616"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b616_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b616_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB606"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b606_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b606_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		
		//0xB627,0xB617,0xB607
		function get_reg20()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB627"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b627_" + index).attr("checked", true);
					else
						$("#cb_b627_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB617"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b617_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b617_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB607"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b607_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b607_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB628,0xB618,0xB608
		function get_reg21()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB628"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b628_" + index).attr("checked", true);
					else
						$("#cb_b628_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB618"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b618_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b618_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB608"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b608_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b608_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB629,0xB619,0xB609
		function get_reg22()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB629"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b629_" + index).attr("checked", true);
					else
						$("#cb_b629_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB619"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b619_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b619_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB609"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b609_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b609_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB62A,0xB61A,0xB60A
		function get_reg23()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62A"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62a_" + index).attr("checked", true);
					else
						$("#cb_b62a_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61A"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61a_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61a_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60A"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60a_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60a_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		//0xB62B,0xB61B,0xB60B
		function get_reg24()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62B"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62b_" + index).attr("checked", true);
					else
						$("#cb_b62b_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61B"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61b_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61b_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60B"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60b_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60b_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		//0xB62C,0xB61C,0xB60C
		function get_reg25()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62C"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62c_" + index).attr("checked", true);
					else
						$("#cb_b62c_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61C"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61c_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61c_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60C"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60c_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60c_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB62D,0xB61D,0xB60D
		function get_reg26()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62D"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62d_" + index).attr("checked", true);
					else
						$("#cb_b62d_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61D"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61d_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61d_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60D"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60d_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60d_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		//0xB62E,0xB61E,0xB60E
		function get_reg27()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62E"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62e_" + index).attr("checked", true);
					else
						$("#cb_b62e_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61E"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61e_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61e_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60C"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60e_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60e_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		//0xB62F,0xB61F,0xB60F
		function get_reg28()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB62F"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b62f_" + index).attr("checked", true);
					else
						$("#cb_b62f_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB61F"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b61f_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b61f_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB60F"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b60f_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b60f_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}


		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			$("#btn_b029_get").click(function(){
				get_reg();
			});

			$("#btn_b018_get").click(function(){
				get_reg1();
			});

			$("#btn_b02b_get").click(function(){
				get_reg2();
			});

			$("#btn_b019_get").click(function(){
				get_reg3();
			});
			
			$("#btn_b01a_get").click(function(){
				get_reg4();
			});

			$("#btn_b01b_get").click(function(){
				get_reg5();
			});

			$("#btn_b02a_get").click(function(){
				get_reg6();
			});

			$("#btn_b010_get").click(function(){
				get_reg7();
			});

			$("#btn_b028_get").click(function(){
				get_reg8();
			});

			$("#btn_b02c_get").click(function(){
				get_reg9();
			});

			$("#btn_b1e0_get").click(function(){
				get_reg10();
			});

			$("#btn_b1f0_get").click(function(){
				get_reg11();
			});

			$("#btn_b200_get").click(function(){
				get_reg12();
			});

			$("#btn_b620_get").click(function(){
				get_reg13();
			});

			$("#btn_b621_get").click(function(){
				get_reg14();
			});

			$("#btn_b622_get").click(function(){
				get_reg15();
			});

			$("#btn_b623_get").click(function(){
				get_reg16();
			});

			$("#btn_b624_get").click(function(){
				get_reg17();
			});

			$("#btn_b625_get").click(function(){
				get_reg18();
			});

			$("#btn_b626_get").click(function(){
				get_reg19();
			});

			$("#btn_b627_get").click(function(){
				get_reg20();
			});

			$("#btn_b628_get").click(function(){
				get_reg21();
			});

			$("#btn_b629_get").click(function(){
				get_reg22();
			});
			$("#btn_b62a_get").click(function(){
				get_reg23();
			});
			$("#btn_b62b_get").click(function(){
				get_reg24();
			});
			$("#btn_b62c_get").click(function(){
				get_reg25();
			});
			$("#btn_b62d_get").click(function(){
				get_reg26();
			});
			$("#btn_b62e_get").click(function(){
				get_reg27();
			});
			$("#btn_b62f_get").click(function(){
				get_reg28();
			});			
			$("#update_all").click(function(){
				// alert('update all');
				get_reg();
				get_reg1();
				get_reg2();
				get_reg3();
				get_reg4();
				get_reg5();
				get_reg6();
				get_reg7();
				get_reg8();
				get_reg9();
				get_reg10();
				get_reg11();
				get_reg12();
				get_reg13();
				get_reg14();
				get_reg15();
				get_reg16();
				get_reg17();

				get_reg18();
				get_reg19();
				get_reg20();
				get_reg21();
				get_reg22();
				get_reg23();
				get_reg24();
				get_reg25();

				get_reg26();
				get_reg27();
				get_reg28();
			});


		});
	</script>

</body>
</html>