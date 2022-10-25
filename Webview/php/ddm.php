<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">

	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/bootstrap-switch/bootstrap-switch.min.css" rel="stylesheet">

	<title>DDM</title>

	<style type="text/css">
		.display_resp1{
			background: #FFFFCC;
			font-size: 22px;
			/*font-weight: bolder;*/
		}

	</style>
</head>

<body>

	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>

	<!-- 	<h1>Settings</h1> -->
	<div class="row">

	  <div class="col-md-4">

	  	<h3>DDM</h3>
		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td width="45%" style="line-height: 32px" width="60%">
					TX Power (dBm)
				</td>
				<td class="display_resp1" width="20%">
					<span id="tx_power_text">---</span>

					<br>
				</td>
			</tr>

			<tr>
				<td width="45%" style="line-height: 32px">
					TX Power (dBm)
				</td>
				<td>
					<input type="text" id="tx_power_val" style="width:100px; height:30px">

				</td>
				<td>
		
					<button id="btn_set_tx_power" class="btn btn-primary">Set</button>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					RX Power (dBm)
				</td>
				<td class="display_resp1">
					<span id="rx_power_text">---</span>
				</td>
			</tr>

			<tr class="<?= $Debug?>">
				<td style="line-height: 32px">
					Siop (dBm)
				</td>
				<td class="display_resp1">
					<span id="siop_text">---</span>
				</td>
			</tr>
			<tr class="<?= $Debug?>">
				<td style="line-height: 32px">
					Osnr (dB)
				</td>
				<td class="display_resp1">
					<span id="osnr_text">---</span>
				</td>
			</tr>
			<tr>
				<td style="line-height: 32px">
					Case Temperature (ºC)
				</td>
				<td class="display_resp1">
					<span id="case_temp_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					Vcc (V)
				</td>
				<td class="display_resp1">
					<span id="vcc_text">---</span>
				</td>
			</tr>		

			<!-- 			
			<tr class="<//?= $Debug?>">
				<td style="line-height: 32px">
					DSP Junction Temperature (ºC)
				</td>
				<td class="display_resp1">
					<span id="dsp_junction_temp_text">---</span>
				</td>
			</tr>

			<tr class="<//?= $Debug?>">
				<td style="line-height: 32px">
					DSP Junction Avg Temperature (ºC)
				</td>
				<td class="display_resp1">
					<span id="dsp_avg_temp_text">---</span>
				</td>
			</tr> 
			-->

			<!-- DSP temperature1 HRX_2 (module extended temperatures monitor value), unit 1/256 °C
			DSP temperature2 LRX(module extended temperatures monitor value), unit 1/256 °C
			DSP temperature3 LTX_V(module extended temperatures monitor value), unit 1/256 °C
			DSP temperature4 HTX_TOP_0(module extended temperatures monitor value), unit 1/256 °C
 			-->	

		</table>


		<span style="color: #ccc;font-size: 18px;margin-right: 8px">Monitor</span>
		<input type="checkbox" name="btn_monitor">
		&nbsp;&nbsp;&nbsp;&nbsp;
		<button id="btn_get_ddm_values" class="btn btn-success">Get</button>

		<!--
		<h3>MDIO Read/Write</h3>
		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td width="20%">
					Register
				</td>
				<td>
					<input type="text" id="mdio_reg"  style="width:100px; height:30px">
				</td>
			</tr>
			<tr>
				<td>
					Value
				</td>
				<td>
					<input type="text" id="mdio_val"  style="width:100px; height:30px">
				</td>
			</tr>
			<tr>
				<td colspan=3>
					<button id="btn_get_mdio_val" class="btn btn-success">Get</button>
					&nbsp;&nbsp;
					<button id="btn_set_mdio_val" class="btn btn-primary">Set</button>
				</td>
			</tr>
		</table>
		-->
	  </div>

	  <div class="col-md-4">
	  	<h3 style="color: #ffffff">DDM</h3>
		<table class="table table-hover .table-responsive table-condensed">

			<tr>
				<td style="line-height: 32px" width="80%">
					DSP temperature1 HRX_2
				</td>
				<td class="display_resp1">
					<span id="dt1_hrx2_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					DSP temperature2 LRX
				</td>
				<td class="display_resp1">
					<span id="dt2_lrx_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					DSP temperature3 LTX_V
				</td>
				<td class="display_resp1">
					<span id="dt3_ltx_v_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					DSP temperature4 HTX_TOP_0
				</td>
				<td class="display_resp1">
					<span id="dt4_htx_top_0_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					Laser Bias Current (mA)
				</td>
				<td class="display_resp1">
					<span id="Laser_Bias_Current_text">---</span>
				</td>
			</tr>

			<tr>
				<td style="line-height: 32px">
					ITLA Case Temperature
				</td>
				<td class="display_resp1">
					<span id="ITLA_Case_Temperature_text">---</span>
				</td>
			</tr>
	
			<tr>
				<td style="line-height: 32px">
					ITLA Laser Temperature
				</td>
				<td class="display_resp1">
					<span id="ITLA_Laser_Temperature_text">---</span>
				</td>
			</tr>

<!-- 			<tr>
				<td style="line-height: 32px">
					Rx Input Total Power (dbm)
				</td>
				<td class="display_resp1">
					<span id="Rx_Input_Total_Power_text">---</span>
				</td>
			</tr> -->


		</table>

	  </div>
	</div>

	<br><br>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/bootstrap-switch/bootstrap-switch.min.js"></script>	

	<script type="text/javascript">
		var t;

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

		function btn_get_ddm_values()
		{
			url = "cgi/cgi_ddm.php?opt=btn_get_ddm_values";
			$.get(url, function(data, status){
				console.log(data);
				ret = data.split(',')
				$("#tx_power_text").html(ret[0]);
				$("#rx_power_text").html(ret[1]);
				$("#siop_text").html(ret[2]);
				$("#osnr_text").html(ret[13]);
				$("#case_temp_text").html(ret[3]);
				$("#vcc_text").html(ret[4]);
				// $("#dsp_junction_temp_text").html(ret[5]);
				// $("#dsp_avg_temp_text").html(ret[6]);

				$("#dt1_hrx2_text").html(ret[5]);
				$("#dt2_lrx_text").html(ret[6]);
				$("#dt3_ltx_v_text").html(ret[7]);
				$("#dt4_htx_top_0_text").html(ret[8]);

				$("#Laser_Bias_Current_text").html(ret[9]);
				$("#ITLA_Case_Temperature_text").html(ret[10]);
				$("#ITLA_Laser_Temperature_text").html(ret[11]);
				// $("#Rx_Input_Total_Power_text").html(ret[12]);
			});
		}

		function update_ddm_vals()
		{
			btn_get_ddm_values();
			t = setTimeout(update_ddm_vals, 1500);
		}

		function stop_update_ddm_vals()
		{
			clearTimeout(t);
		}

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			$("[name='btn_monitor']").bootstrapSwitch(
				{  
				    onText:"ON",  
				    // onText:"<i class='glyphicon glyphicon-eye-open'></i>",
				    offText:"OFF",  
				    // offText:"<i class='glyphicon glyphicon-eye-close'></i>",
				    onColor:"success",  
				    offColor:"danger",  
				    size:"small",  
				    onSwitchChange:function(event,state){  
				        if(state==true){  
				           console.log('ON...');  
				           update_ddm_vals();
				        }else{  
				           console.log('OFF...');  
				           stop_update_ddm_vals();
				        }  
				    }  
				}
			);

			$("#btn_get_ddm_values").click(function(){
				console.log("btn_get_ddm_values...");
				btn_get_ddm_values();
			});

			$("#btn_set_tx_power").click(function(){
				var tx_power_val =  $("#tx_power_val").val();
				console.log("btn_set_tx_power...");
				url = "cgi/cgi_ddm.php?opt=btn_set_tx_power" + "&tx_power_val=" + tx_power_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

		$("#btn_set_mdio_val").click(function(){
				mdio_reg 	= $("#mdio_reg").val();
				mdio_val 	= $("#mdio_val").val();
				url = "cgi/cgi_ddm.php?opt=btn_set_mdio_val" + "&mdio_reg=" + mdio_reg + "&mdio_val=" + mdio_val;
				
				$.get(url, function(data, status){
					console.log(data);
				});
			});

		$("#btn_get_mdio_val").click(function(){
				mdio_reg 	= $("#mdio_reg").val();
				url = "cgi/cgi_ddm.php?opt=btn_get_mdio_val" + "&mdio_reg=" + mdio_reg;
				$.get(url, function(data, status){
					console.log(data);
					$("#mdio_val").val(data);
				});
		});		

		});
	</script>

</body>
</html>