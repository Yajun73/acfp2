<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">

	<link rel="stylesheet" href="./assets/resources/jquery-ui/jquery-ui.complete.min.css"/>
	<link rel="stylesheet" href="./assets/resources/jspanel/jquery.jspanel.css"/>
	<link href="./assets/toastr.min.css" rel="stylesheet">

	<title>DSP</title>
	<style type="text/css">
		input {
			font-size: 11px;
		}
		.long_input{
			width: 240px;
		}
		select {
			font-size: 11px;
		}

		.jsPanel-content.jsPanel-theme-light {
		
		    color: #1563ff;
		    font-family: tahoma,arial,verdana,sans-serif;
		}

	</style>
</head>

<body>
	
	<?php include 'menu.php' ?>
	<!-- 	<h1>DSP</h1> -->
	<div class="row">
	  <div class="col-md-5">
<!-- 			<table class="table table-hover table-condensed">
				<tr>
					<td>
						<button class="btn btn-success" id="btn_start_up">
						<i class="fa fa-bolt"></i> DSP Startup
						</button>
						<div class="progress" style="margin-top:10px;margin-bottom: 0px">
							<div class="progress-bar" role="progressbar" aria-valuenow="0" aria-valuemin="0" aria-valuemax="100" style="width: 100%" id="progress_val">
							</div>
						</div>
					</td>

				</tr>


			</table> -->
	  </div>
	  <div class="col-md-7">
	  </div>

	</div>

	<div class="row">
 	<div class="col-md-12">
		<table id="t_dac" class="table table-hover .table-responsive table-condensed">

		<?php 
			$yaml = file_get_contents('./dsp_api.yaml');
			$arr = yaml_parse($yaml);

			for ($i=0; $i<count($arr);$i++)
			{
		?>
			<tr>
				<td>
					<span style="font-size: 13px"> 
					<?= "#". ($i+1) . " " . $arr[$i][":cmd"] ?><br>
					</span>
					<?php 
						$cmdword_str = '';
						$cmdword = $arr[$i][":cmdword"];
						for($ii=0; $ii<count($cmdword);$ii++)
						{
							if( ($ii+1) == count($cmdword))
								//$cmdword_str = $cmdword_str . dechex($cmdword[$ii]);
								$cmdword_str = $cmdword_str . ($cmdword[$ii]);
							else
								//$cmdword_str = $cmdword_str . dechex($cmdword[$ii]) . ',';
								$cmdword_str = $cmdword_str . ($cmdword[$ii]) . ',';
						}

						$cmd = $arr[$i][":cmd"];
					?>
					<button class="btn btn-sm btn-success btn-apis" cmd="<?= $cmd ?>" cmdword="<?= $cmdword_str ?>">
						Send
					</button>
				</td>

				<?php
				if(!empty($arr[$i][":params"]))
				{
					$params_count = count($arr[$i][":params"]);
					for($j=0; $j<count($arr[$i][":params"]); $j++)
					{
						$position_str = '';
						$position = $arr[$i][":params"][$j][":position"];
						for($ii=0; $ii<count($position);$ii++)
						{
							if( ($ii+1) == count($position))
								$position_str = $position_str . ($position[$ii]);
							else
								$position_str = $position_str . ($position[$ii]) . ',';
						}

						$params_type = $arr[$i][":params"][$j][":type"];
						$params_multiply_factor = (!empty($arr[$i][":params"][$j][":multiply_factor"])) ? $arr[$i][":params"][$j][":multiply_factor"] : 1;

						if($params_type == 'Hexadecimal')
						{
							$params_title = $arr[$i][":params"][$j][":name"] . " | " . 'Hexadecimal value';
						}
						else
						{
							$params_range = (!empty($arr[$i][":params"][$j][":range"])) ? implode(',', $arr[$i][":params"][$j][":range"]) : '';
							$params_title = $arr[$i][":params"][$j][":name"] . " | " . $params_range;
						}

				?>
					<td> 
						<a style="color:#666;font-size:11px" title="<?=  $params_title;  ?>">
							<?php   
							$param_name = $arr[$i][":params"][$j][":name"]; 
							if(strlen ($param_name) > 18)
								echo substr($arr[$i][":params"][$j][":name"], 0, 18 ) . "...";
							else
								echo $param_name;
							?>		
						</a>
						<br>
						<?php
						if( $arr[$i][":params"][$j][":type"] == "Choice") {
						?>
							<select style="width:110px; height:30px" params_multiply_factor=<?= $params_multiply_factor ?> params_type="<?= $params_type ?>" position="<?= $position_str ?>">
								<?php 
									$choices_arr = $arr[$i][":params"][$j][":choices"];
									for($m=0; $m<count($choices_arr); $m++){
									$vals =  explode('-', $choices_arr[$m]);
									$val = trim($vals[0]);
								?>
								<option value="<?= $val ?>"><?= $choices_arr[$m] ?></option>
								<?php } ?>
							</select>
						<?php } else { ?>
							<input type="text" name="text1" value=0 placeholder="<?= $params_type ?>" params_multiply_factor=<?= $params_multiply_factor ?>  params_type="<?= $params_type ?>" position="<?= $position_str ?>"  style="width:110px; height:30px">
						<?php } ?>

					</td>

				<?php
					}
				}
				?>
			</tr>

		<?php
			}
		 ?>


		<!-- the following is ... begin -->
		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> ber<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="btn_ber()">
			Send
			</button>
			</td>
		</tr>


		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> PRBS_ber<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="btn_PRBS_ber()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="lane | ">
			lane		
			</a>
			<br>
			<select style="width:110px; height:30px" id="PRBS_ber_p1">
			<option value="0">HOST_LANE_0 </option>
			<option value="1">HOST_LANE_1</option>
			<option value="2">HOST_LANE_2 </option>
			<option value="3">HOST_LANE_3</option>
			<option value="4">HOST_LANE_4 </option>
			<option value="5">HOST_LANE_5 </option>
			<option value="6">HOST_LANE_6</option>
			<option value="7">HOST_LANE_7</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> PreFECber<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="btn_PreFECber()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="direction | ">
			direction		
			</a>
			<br>
			<select style="width:110px; height:30px" id="PreFECber_p1">
			<option value="1">1 - INGRESS</option>
			<option value="2">2 - EGRESS</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetHostUnframedTestPatternCheckerStatistics<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="btn_GetHostUnframedTestPatternCheckerStatistics()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="lane | ">
			lane		
			</a>
			<br>
			<select style="width:110px; height:30px" id="GetHostUnframedTestPatternCheckerStatistics_p1">
			<option value="0">HOST_LANE_0 </option>
			<option value="1">HOST_LANE_1</option>
			<option value="2">HOST_LANE_2 </option>
			<option value="3">HOST_LANE_3</option>
			<option value="4">HOST_LANE_4 </option>
			<option value="5">HOST_LANE_5 </option>
			<option value="6">HOST_LANE_6</option>
			<option value="7">HOST_LANE_7</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_line_ingress_status<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_line_ingress_status()">
			Send
			</button>
			</td>
		</tr>
		
		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> SetPcsTestPatternGeneratorConfig<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="SetPcsTestPatternGeneratorConfig()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> SetPcsTestPatternCheckerConfig<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="SetPcsTestPatternCheckerConfig()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> SetCoreCfecTestPatternGeneratorConfig<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="SetCoreCfecTestPatternGeneratorConfig()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> SetCoreCfecTestPatternCheckerConfig<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="SetCoreCfecTestPatternCheckerConfig()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_PcsTestPatternCheckerStatistics<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_PcsTestPatternCheckerStatistics()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_CoreCfecTestPatternCheckerCounters<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_CoreCfecTestPatternCheckerCounters()">
			Send
			</button>
			</td>
		</tr>
		
		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_FawErrorStatistics<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_FawErrorStatistics()">
			Send
			</button>
			</td>
		</tr>


		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> RunDiagnosticUnitCapture<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="RunDiagnosticUnitCapture()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="Signal Source | ">
			Signal Source
			</a>
			<br>
			<select style="width:110px; height:30px" id="RunDiagnosticUnitCapture_p1">
			<option value="1">1 - DU_SIGNAL_SOURCE_ADC_OUTPUT</option>
			<option value="2">2 - DU_SIGNAL_SOURCE_FCR_OUTPUT</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_diagnostic_unit_capture_data<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_diagnostic_unit_capture_data()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineOpticalChannelMonitorsItem<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineOpticalChannelMonitorsItem()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="Signal Source | ">
			Signal Source
			</a>
			<br>
			<select style="width:110px; height:30px" id="GetLineOpticalChannelMonitorsItem_p1">
			<option value="0">0 - Q</option>
			<option value="1">1 - CD</option>
			<option value="2">2 - DGD</option>
			<option value="3">3 - RESERVED</option>
			<option value="4">4 - PDL</option>
			<option value="5">5 - OSNR</option>
			<option value="6">6 - ESNR</option>
			<option value="7">7 - CFO</option>
			<option value="8">8 - EVM</option>
			<option value="9">9 - RESERVED</option>
			<option value="10">10 - MER</option>
			<option value="11">11 - RX_ANGLE_H</option>
			<option value="12">12 - RX_ANGLE_V</option>
			<option value="13">13 - RX_GAIN_MISMATCH_H</option>
			<option value="14">14 - RX_GAIN_MISMATCH_V</option>
			<option value="15">15 - RX_SKEW_H</option>
			<option value="16">16 - RX_SKEW_V</option>
			<option value="17">17 - RX_DC_H</option>
			<option value="18">18 - RX_DC_V</option>
			<option value="19">19 - TX_ANGLE_H</option>
			<option value="20">20 - TX_ANGLE_V</option>
			<option value="21">21 - TX_GAIN_MISMATCH_H</option>
			<option value="22">22 - TX_GAIN_MISMATCH_V</option>
			<option value="23">23 - TX_SKEW_H</option>
			<option value="24">24 - TX_SKEW_V</option>
			<option value="25">25 - RESERVED</option>
			<option value="26">26 - RESERVED</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_transceiver_mode<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_transceiver_mode()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_ism_status<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_ism_status()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_DiagnosticUnitCaptureData<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_DiagnosticUnitCaptureData()">
			Send
			</button>
			</td>
		</tr>


		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_GetTemperature<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_GetTemperature()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_0 | ">
			sensor_id_0		
			</a>
			<br>
			<select style="width:110px; height:30px" id="sensor_id_0_p1">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_1 | ">
			sensor_id_1	
			</a>
			<br>
			<select style="width:110px; height:30px" id="sensor_id_1_p2">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_2 | ">
			sensor_id_2		
			</a>
			<br>
			<select style="width:110px; height:30px" id="sensor_id_2_p3">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_3 | ">
			sensor_id_3		
			</a>
			<br>
			<select style="width:110px; height:30px" id="sensor_id_3_p4">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>						
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetTemperature<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetTemperature()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_0 | ">
			sensor_id_0		
			</a>
			<br>
			<select style="width:110px; height:30px" id="G_sensor_id_0_p1">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_1 | ">
			sensor_id_1	
			</a>
			<br>
			<select style="width:110px; height:30px" id="G_sensor_id_1_p2">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_2 | ">
			sensor_id_2		
			</a>
			<br>
			<select style="width:110px; height:30px" id="G_sensor_id_2_p3">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="sensor_id_3 | ">
			sensor_id_3		
			</a>
			<br>
			<select style="width:110px; height:30px" id="G_sensor_id_3_p4">
				<option value="0">HRX_0(0)</option>
				<option value="1">HRX_1(1)</option>
				<option value="2">HRX_2(2)</option>
				<option value="3">HRX_3(3)</option>
				<option value="4">HTX_0(4)</option>
				<option value="5">HTX_1(5)</option>
				<option value="6">HTX_2(6)</option>
				<option value="7">HTX_3(7)</option>
				<option value="8">LRX(8)</option>
				<option value="9">LTX_H(9)</option>
				<option value="10">LTX_V(10)</option>
				<option value="11">HTX_TOP_0(11)</option>
				<option value="12">HTX_TOP_1(12)</option>
				<option value="13">PLL_TOP(13)</option>
			</select>
			</td>						
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> get_ReadLinePowerSupply<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="get_ReadLinePowerSupply()">
			Send
			</button>
			</td>
			<td> 
			<a style="color:#666;font-size:11px" title="lane | ">
			lane		
			</a>
			<br>
			<select style="width:110px; height:30px" id="lane_p1">
			<option value="0">LINE_LANE_HI(0) </option>
			<option value="1">LINE_LANE_HQ(1)</option>
			<option value="2">LINE_LANE_VI(2) </option>
			<option value="3">LINE_LANE_VQ(3)</option>
			</select>
			</td>
		</tr>

		<tr>
			<td>
				<span style="font-size: 13px"> 
				<?= "#". (++$i) ?> SetLineIngressSkew<br>
				</span>
				<button class="btn btn-sm btn-success" onclick="SetLineIngressSkew()">
				Send
				</button>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="polarization | ">
				polarization		
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineIngressSkew_p1">
				<option value="0">0 - POLARIZATION_H</option>
				<option value="1">1 - POLARIZATION_V</option>
				</select>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="skew_phase_i | ">
				skew_phase_i		
				</a>
				<br>
				<input type="text" value=0  style="width:110px; height:30px" id="SetLineIngressSkew_p2">
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineIngressSkew<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineIngressSkew()">
			Send
			</button>
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="polarization | ">
				polarization		
				</a>
				<br>
				<select style="width:110px; height:30px" id="GetLineIngressSkew_p1">
				<option value="0">0 - POLARIZATION_H</option>
				<option value="1">1 - POLARIZATION_V</option>
				</select>
			</td>
		</tr>


		<tr>
			<td>
				<span style="font-size: 13px"> 
				<?= "#". (++$i) ?> SetLineEgressHighSrPreEmphasis<br>
				</span>
				<button class="btn btn-sm btn-success" onclick="SetLineEgressHighSrPreEmphasis()">
				Send
				</button>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="lane | ">
				lane
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineEgressHighSrPreEmphasis_p1">
				<option value="0">0 - HI</option>
				<option value="1">1 - HQ</option>
				<option value="2">2 - VI</option>
				<option value="3">3 - VQ</option>
				</select>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="coefficients | ">
				coefficients (15 numbers separated by commas)
				</a>
				<br>
				<input class="long_input" type="text" value=0  style="height:30px" id="SetLineEgressHighSrPreEmphasis_p2">
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="enable | ">
				enable		
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineEgressHighSrPreEmphasis_p3">
				<option value="0">0 - DISABLE</option>
				<option value="1">1 - ENABLE</option>
				</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineEgressHighSrPreEmphasis<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineEgressHighSrPreEmphasis()">
			Send
			</button>
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="line lane selector | ">
				line lane selector		
				</a>
				<br>
				<select style="width:110px; height:30px" id="GetLineEgressHighSrPreEmphasis_p1">
				<option value="0">0 - HI</option>
				<option value="1">1 - HQ</option>
				<option value="2">2 - VI</option>
				<option value="3">3 - VQ</option>
				</select>
			</td>
		</tr>


		<tr>
			<td>
				<span style="font-size: 13px"> 
				<?= "#". (++$i) ?> SetLineEgressLaneMute<br>
				</span>
				<button class="btn btn-sm btn-success" onclick="SetLineEgressLaneMute()">
				Send
				</button>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="lane | ">
				lane
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineEgressLaneMute_p1">
					<option value="0">LINE_LANE_HI(0) </option>
					<option value="1">LINE_LANE_HQ(1)</option>
					<option value="2">LINE_LANE_VI(2) </option>
					<option value="3">LINE_LANE_VQ(3)</option>
				</select>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="enable | ">
				enable		
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineEgressLaneMute_p2">
				<option value="0">0 - DISABLE</option>
				<option value="1">1 - ENABLE</option>
				</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineEgressLaneMute<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineEgressLaneMute()">
			Send
			</button>
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="lane | ">
				lane		
				</a>
				<br>
				<select style="width:110px; height:30px" id="GetLineEgressLaneMute_p1">
					<option value="0">LINE_LANE_HI(0) </option>
					<option value="1">LINE_LANE_HQ(1)</option>
					<option value="2">LINE_LANE_VI(2) </option>
					<option value="3">LINE_LANE_VQ(3)</option>
				</select>
			</td>
		</tr>		


		<tr>
			<td>
				<span style="font-size: 13px"> 
				<?= "#". (++$i) ?> SetLineIngressAgcConfig<br>
				</span>
				<button class="btn btn-sm btn-success" onclick="SetLineIngressAgcConfig()">
				Send
				</button>
			</td>
	
			<td> 
				<a style="color:#666;font-size:11px" title="lane | ">
				lane
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineIngressAgcConfig_p1">
					<option value="0">LINE_LANE_HI(0)</option>
					<option value="1">LINE_LANE_HQ(1)</option>
					<option value="2">LINE_LANE_VI(2)</option>
					<option value="3">LINE_LANE_VQ(3)</option>
				</select>
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="signal_reference | ">
				signal_reference		
				</a>
				<br>
				<input type="text" value=0  style="width:110px; height:30px" id="SetLineIngressAgcConfig_p2">
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="signal_gain | ">
				signal_gain		
				</a>
				<br>
				<input type="text" value=0  style="width:110px; height:30px" id="SetLineIngressAgcConfig_p3">
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="signal_max | ">
				signal_max		
				</a>
				<br>
				<input type="text" value=0  style="width:110px; height:30px" id="SetLineIngressAgcConfig_p4">
			</td>
			<td> 
				<a style="color:#666;font-size:11px" title="signal_min | ">
				signal_min		
				</a>
				<br>
				<input type="text" value=0  style="width:110px; height:30px" id="SetLineIngressAgcConfig_p5">
			</td>						

			<td> 
				<a style="color:#666;font-size:11px" title="enable | ">
				enable		
				</a>
				<br>
				<select style="width:110px; height:30px" id="SetLineIngressAgcConfig_p6">
				<option value="0">0 - DISABLE</option>
				<option value="1">1 - ENABLE</option>
				</select>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineIngressAgcConfig<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineIngressAgcConfig()">
			Send
			</button>
			</td>

			<td> 
				<a style="color:#666;font-size:11px" title="lane | ">
				lane		
				</a>
				<br>
				<select style="width:110px; height:30px" id="GetLineIngressAgcConfig_p1">
					<option value="0">LINE_LANE_HI(0) </option>
					<option value="1">LINE_LANE_HQ(1)</option>
					<option value="2">LINE_LANE_VI(2) </option>
					<option value="3">LINE_LANE_VQ(3)</option>
				</select>
			</td>
		</tr>		

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> GetLineOpticalChannelMonitorsAll<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="GetLineOpticalChannelMonitorsAll()">
			Send
			</button>
			</td>
		</tr>

		<tr>
			<td>
			<span style="font-size: 13px"> 
			<?= "#". (++$i) ?> CheckHostPowerSupply<br>
			</span>
			<button class="btn btn-sm btn-success" onclick="CheckHostPowerSupply()">
			Send
			</button>
			</td>
		</tr>


		<!-- the following is ... end -->
		</table>

	  </div>


	</div>



	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/resources/jquery-ui/jquery-ui-complete.min.js"></script>
	<!-- <script src="./assets/resources/jquery-ui-touch-punch/jquery.ui.touch-punch.min.js"></script> -->
	<script src="./assets/resources/jspanel/jquery.jspanel.min.js"></script>
	<script src="./assets/toastr.min.js"></script>	
	  
	<script type="text/javascript">
		var i = 0;

		function get_status(data)
		{
			if(data == "OK")
			{
				$("#status").html(data);
				var curr_prog = 100;
				$("#progress_val").html(curr_prog + "% " + data +" !" );
				$("#progress_val").attr("aria-valuenow", curr_prog) ;
				$("#progress_val").attr("style", "width: "+ curr_prog + "%") ;
				$("#progress_val").attr("class", "progress-bar progress-bar-success") ;
			}
			else
			{
				$("#status").html(data);
				var curr_prog = 50;
				$("#progress_val").html(curr_prog + "% " + data +" !" );
				$("#progress_val").attr("aria-valuenow", curr_prog) ;
				$("#progress_val").attr("style", "width: "+ curr_prog + "%") ;
				$("#progress_val").attr("class", "progress-bar progress-bar-danger progress-bar-striped") ;
			}
		}


		function jump_last_line()
		{
			var d = window.top.document.getElementById("api_info").scrollHeight;
			window.top.document.getElementById("api_info").scrollTop = d;
		}

	
		$(document).ready(function(){
			toastr["success"]("Press Ctrl + F to search ");
            $.jsPanel({
                position: {left: 580, top: 70},
				title: 'DSP API Info',
				size:  {width: 760, height: 387},
				content: '<textarea  spellcheck="false" id="api_info" cols=105 rows=21 style="background-color:#fff; font-size:14px"></textarea>',
                theme: 'light'
            });
			// parent.document.all("dsp_api").style.height=document.body.scrollHeight-200; 

			$("#btn_start_up").click(function(){
				//$("#btn_get_dsp_loading").show();
				$("#progress_val").attr("class", "progress-bar progress-bar-success progress-bar-striped active") ;
				$("#progress_val").html("Starting ...");

				url = "cgi/cgi_dsp.php?opt=startup";
				$.get(url, function(data, status){
					console.log(data);
					get_status(data);
					//$("#status").html(data);
				});
			});

			$("#clean").click(function(){
				$("#api_info").html('');
			});


			$(".btn-apis").click(function(){
				var cmd = $(this).attr('cmd');
				var cmdword = $(this).attr('cmdword');
				var params_str = ''
				var position_str = ''
				var params_type_str = ''
				var params_multiply_factor_str = ''

				//var api_info = window.top.document.getElementById("api_info");

				$("#api_info", window.top.document).append("send: " + cmd +" : " + cmdword + "\r\n");

				var parent = $(this).parent().nextAll('td');
				parent.each(function(i){
					//alert($(this).find(':input').val());
					params = $(this).find(':input').val();
					params_str = params_str + params + ',';

					position =  $(this).find(':input').attr('position');
					position_str = position_str + position + '|';

					params_type = $(this).find(':input').attr('params_type');
					params_type_str = params_type_str + params_type + '|';

					params_multiply_factor = $(this).find(':input').attr('params_multiply_factor');
					params_multiply_factor_str = params_multiply_factor_str + params_multiply_factor + '|';


					$("#api_info", window.top.document).append("params#" + i + ": "  + params + ">>>params_type: " + params_type + ">>>position: " + position + "\r\n");
				});

				$("#api_info", window.top.document).append("--------------------------------------------------------------------------------\r\n");
				//alert(params_str);

				url = "cgi/cgi_dsp.php?opt=set_api" + "&cmdword=" + cmdword + "&params_str=" + params_str + "&position_str=" + position_str + "&params_type_str=" + params_type_str + "&cmd=" + cmd + "&params_multiply_factor_str=" + params_multiply_factor_str ;
				$.get(url, function(data, status){
					console.log("resp...");
					console.log(data);

					$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

					//Jump to the last line
					jump_last_line();
				});

				
			});

		});

		// the following listening some command buttons, begin
		function btn_ber()
		{
			// alert("btn_ber");
			url = "cgi/cgi_dsp.php?opt=set_btn_ber";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function btn_PRBS_ber()
		{
			// alert("btn_PRBS_ber");
			var p1 = $("#PRBS_ber_p1").val();
			url = "cgi/cgi_dsp.php?opt=set_btn_PRBS_ber" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}
		

		function btn_PreFECber()
		{
			// alert("btn_PreFECber");
			var p1 = $("#PreFECber_p1").val();
			url = "cgi/cgi_dsp.php?opt=set_btn_PreFECber" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function btn_GetHostUnframedTestPatternCheckerStatistics()
		{
			// alert("btn_GetHostUnframedTestPatternCheckerStatistics");
			var p1 = $("#GetHostUnframedTestPatternCheckerStatistics_p1").val();
			url = "cgi/cgi_dsp.php?opt=set_btn_GetHostUnframedTestPatternCheckerStatistics" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_line_ingress_status()
		{
			url = "cgi/cgi_dsp.php?opt=get_line_ingress_status";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}
		
		function SetPcsTestPatternGeneratorConfig()
		{
			url = "cgi/cgi_dsp.php?opt=SetPcsTestPatternGeneratorConfig";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}
		
		function SetPcsTestPatternCheckerConfig()
		{
			url = "cgi/cgi_dsp.php?opt=SetPcsTestPatternCheckerConfig";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function SetCoreCfecTestPatternGeneratorConfig()
		{
			url = "cgi/cgi_dsp.php?opt=SetCoreCfecTestPatternGeneratorConfig";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function SetCoreCfecTestPatternCheckerConfig()
		{
			url = "cgi/cgi_dsp.php?opt=SetCoreCfecTestPatternCheckerConfig";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_PcsTestPatternCheckerStatistics()
		{
			url = "cgi/cgi_dsp.php?opt=get_PcsTestPatternCheckerStatistics";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_CoreCfecTestPatternCheckerCounters()
		{
			url = "cgi/cgi_dsp.php?opt=get_CoreCfecTestPatternCheckerCounters";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_FawErrorStatistics()
		{
			url = "cgi/cgi_dsp.php?opt=get_FawErrorStatistics";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function RunDiagnosticUnitCapture()
		{
			// alert("RunDiagnosticUnitCapture");
			var p1 = $("#RunDiagnosticUnitCapture_p1").val();
			url = "cgi/cgi_dsp.php?opt=RunDiagnosticUnitCapture" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_diagnostic_unit_capture_data()
		{
			url = "cgi/cgi_dsp.php?opt=get_diagnostic_unit_capture_data";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineOpticalChannelMonitorsItem()
		{
			var p1 = $("#GetLineOpticalChannelMonitorsItem_p1").val();
			url = "cgi/cgi_dsp.php?opt=GetLineOpticalChannelMonitorsItem" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}		

		function get_transceiver_mode()
		{
			url = "cgi/cgi_dsp.php?opt=get_transceiver_mode";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_ism_status()
		{
			url = "cgi/cgi_dsp.php?opt=get_ism_status";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function get_DiagnosticUnitCaptureData()
		{
			url = "cgi/cgi_dsp.php?opt=get_DiagnosticUnitCaptureData";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}


		function get_GetTemperature()
		{
			var p1 = $("#sensor_id_0_p1").val();
			var p2 = $("#sensor_id_1_p2").val();
			var p3 = $("#sensor_id_2_p3").val();
			var p4 = $("#sensor_id_3_p4").val();
			url = "cgi/cgi_dsp.php?opt=get_GetTemperature" + "&p1=" + p1 + "&p2=" + p2 + "&p3=" + p3 + "&p4=" + p4;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}


		function GetTemperature()
		{
			var p1 = $("#G_sensor_id_0_p1").val();
			var p2 = $("#G_sensor_id_1_p2").val();
			var p3 = $("#G_sensor_id_2_p3").val();
			var p4 = $("#G_sensor_id_3_p4").val();
			url = "cgi/cgi_dsp.php?opt=GetTemperature" + "&p1=" + p1 + "&p2=" + p2 + "&p3=" + p3 + "&p4=" + p4;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}



		function get_ReadLinePowerSupply()
		{
			var p1 = $("#lane_p1").val();
	
			url = "cgi/cgi_dsp.php?opt=get_ReadLinePowerSupply" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function SetLineIngressSkew()
		{
			var p1 = $("#SetLineIngressSkew_p1").val();
			var p2 = $("#SetLineIngressSkew_p2").val();
			url = "cgi/cgi_dsp.php?opt=SetLineIngressSkew" + "&p1=" + p1 + "&p2=" + p2;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineIngressSkew()
		{
			var p1 = $("#GetLineIngressSkew_p1").val();
			url = "cgi/cgi_dsp.php?opt=GetLineIngressSkew" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function SetLineEgressHighSrPreEmphasis()
		{
			var p1 = $("#SetLineEgressHighSrPreEmphasis_p1").val();
			var p2 = $("#SetLineEgressHighSrPreEmphasis_p2").val();
			var p3 = $("#SetLineEgressHighSrPreEmphasis_p3").val();

			url = "cgi/cgi_dsp.php?opt=SetLineEgressHighSrPreEmphasis" + "&p1=" + p1 + "&p2=" + p2+ "&p3=" + p3;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineEgressHighSrPreEmphasis()
		{
			var p1 = $("#GetLineEgressHighSrPreEmphasis_p1").val();

			url = "cgi/cgi_dsp.php?opt=GetLineEgressHighSrPreEmphasis" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}


		function SetLineEgressLaneMute()
		{
			var p1 = $("#SetLineEgressLaneMute_p1").val();
			var p2 = $("#SetLineEgressLaneMute_p2").val();

			url = "cgi/cgi_dsp.php?opt=SetLineEgressLaneMute" + "&p1=" + p1 + "&p2=" + p2;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineEgressLaneMute()
		{
			var p1 = $("#GetLineEgressLaneMute_p1").val();

			url = "cgi/cgi_dsp.php?opt=GetLineEgressLaneMute" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function SetLineIngressAgcConfig()
		{
			var p1 = $("#SetLineIngressAgcConfig_p1").val();
			var p2 = $("#SetLineIngressAgcConfig_p2").val();
			var p3 = $("#SetLineIngressAgcConfig_p3").val();
			var p4 = $("#SetLineIngressAgcConfig_p4").val();
			var p5 = $("#SetLineIngressAgcConfig_p5").val();
			var p6 = $("#SetLineIngressAgcConfig_p6").val();

			url = "cgi/cgi_dsp.php?opt=SetLineIngressAgcConfig" + "&p1=" + p1 + "&p2=" + p2 + "&p3=" + p3 + "&p4=" + p4 + "&p5=" + p5 + "&p6=" + p6;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineIngressAgcConfig()
		{
			var p1 = $("#GetLineIngressAgcConfig_p1").val();

			url = "cgi/cgi_dsp.php?opt=GetLineIngressAgcConfig" + "&p1=" + p1;
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function GetLineOpticalChannelMonitorsAll()
		{
			url = "cgi/cgi_dsp.php?opt=GetLineOpticalChannelMonitorsAll";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}

		function CheckHostPowerSupply()
		{
			url = "cgi/cgi_dsp.php?opt=CheckHostPowerSupply";
			$.get(url, function(data, status)
			{
			console.log("resp...");
			console.log(data);
			$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

			//Jump to the last line
			jump_last_line();
			});
		}


		


		// the following listening some command buttons, end
		

	</script>

</body>
</html>