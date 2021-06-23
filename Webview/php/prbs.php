<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - PRBS</title>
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

	  <div class="col-md-7">
	<div id="myTabs">
		<!-- Nav tabs -->
		<ul class="nav nav-tabs" role="tablist">
			<li role="presentation" class="active"><a href="#network" aria-controls="network" role="tab" data-toggle="tab">Network</a></li>
			<li role="presentation"><a href="#host" aria-controls="host" role="tab" data-toggle="tab">Host</a></li>
		</ul>

		<!-- Tab panes -->
		<div class="tab-content">
			<!-- network setting begin-->
			<div role="tabpanel" class="tab-pane active" id="network">
				  <div class="col-md-10">

				  	<h3>Network Lane PRBS</h3>
					<table class="table table-hover .table-responsive table-condensed">
						<!--0. B012.10 -->
						<tr>
							<td width="35%">
							Lane Loop-back
							</td>
							<td>
								<select id="lpb_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: Network lane loop-back</option>
								</select>	
							</td>

							<td width="25%">
								<button id="btn_set_lpb" class="btn btn-primary">Set</button>
								<button id="btn_get_lpb" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--1. B011.14 -->
						<tr>
							<td>
								TX PRBS Generator Enable 
							</td>
							<td>
								<select id="tpge_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: PRBS mode</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_tpge" class="btn btn-primary">Set</button>
								<button id="btn_get_tpge" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--2. B011.13-12 -->
						<tr>
							<td width="50%">
								TX PRBS Pattern
							</td>
							<td>
								<select id="tpp_status" style="width:200px; height:30px">
									<option value="0">00b:2^7</option>
									<option value="1">01b:2^15</option>
									<option value="2">10b:2^23</option>
									<option value="3">11b:2^31</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_tpp" class="btn btn-primary">Set</button>
								<button id="btn_get_tpp" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>


						<!--3.  B012.14 -->
						<tr>
							<td>
								RX PRBS Checker Enable
							</td>
							<td>
								<select id="rpce_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: PRBS mode</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_rpce" class="btn btn-primary">Set</button>
								<button id="btn_get_rpce" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--4. B012.13-12 -->
						<tr>
							<td>
								RX PRBS Pattern
							</td>
							<td>
								<select id="rpp_status" style="width:200px; height:30px">
									<option value="0">00b: 2^7</option>
									<option value="1"> 01b: 2^15</option>
									<option value="2"> 10b: 2^23</option>
									<option value="3"> 11b: 2^31</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_rpp" class="btn btn-primary">Set</button>
								<button id="btn_get_rpp" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>
						

						<!--5. B038-->
						<tr>
							<td>
								Network Lane PRBS Data Bit Count 
							</td>
							<td>
								<input id="nlpdbc_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_nlpdbc" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>
						
						<!--6. B310 -->
						<tr>
							<td>
								Network Lane n PRBS Rx Error Count 
							</td>
							<td>
								<input id="nlnprec_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_nlnprec" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--7. B5C0-B5C2 -->
						<tr>
							<td>
								FEC Corrected Bits count over PM interval 
							</td>
							<td>
								<input id="fcbcopi_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_fcbcopi" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--8. B5C3-B5C4 -->
						<tr>
							<td>
								FEC Uncorrectable Codeword count over PM interval
							</td>
							<td>
								<input id="fuccopi_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_fuccopi" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--9. B01D.4 -->
						<tr>

							<td>
								RX_NETWORK_LOL
							</td>
							<td>
								<i id="rx_net_lol" class='glyphicon glyphicon-stop' style="font-size:32"></i>
							</td>

							<td>
								<button id="btn_get_rx_lol" class="btn btn-success pull-right">Get</button>
							</td>

						</tr>

						<!--10. BER-->
	<!-- 					<tr>

							<td>
								PRE-FEC BER
							</td>
							<td>
								<input id="ber" type="text" style="width:200px; height:30px" >		
							</td>

							<td>
								<button id="btn_start_ber" class="btn btn-primary">Start</button>
								
								<button id="btn_get_ber" class="btn btn-success pull-right">Get</button>
							</td>

						</tr> -->


						<tr>
							<td>
								PRE-FEC BER 
							</td>
							<td>
								<input id="pre_fec_ber" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_pre_fec_ber" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>


					</table>

				  </div>				
			</div> <!-- endof network-->

			<!-- host setting begin-->
			<div role="tabpanel" class="tab-pane" id="host">
	  				<div class="col-md-10">

				  	<h3>Host Lane PRBS Checker</h3>
					<table class="table table-hover .table-responsive table-condensed">
						<!--0. B014.10 -->
						<tr>
							<td  width="35%">
							Lane Loop-back
							</td>
							<td>
								<select id="host_lpb_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: Host lane loop-back</option>
								</select>	
							</td>

							<td  width="25%">
								<button id="btn_set_host_lpb" class="btn btn-primary">Set</button>
								<button id="btn_get_host_lpb" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>


						<!--1. B014.6-5 -->
						<tr>
							<td>
								RX PRBS Pattern
							</td>
							<td>
								<select id="host_rpp_status" style="width:200px; height:30px">
									<option value="0">00b: 2^7</option>
									<option value="1"> 01b: 2^15</option>
									<option value="2"> 10b: 2^23</option>
									<option value="3"> 11b: 2^31</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_host_rpp" class="btn btn-primary">Set</button>
								<button id="btn_get_host_rpp" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--2.  B014.7 -->
						<tr>
							<td>
								RX PRBS Generator Enable
							</td>
							<td>
								<select id="host_rpce_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: PRBS mode</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_host_rpce" class="btn btn-primary">Set</button>
								<button id="btn_get_host_rpce" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						                         
						<!--3. B014.13-12 -->
						<tr>
							<td width="50%">
								TX PRBS Pattern
							</td>
							<td>
								<select id="host_tpp_status" style="width:200px; height:30px">
									<option value="0">00b:2^7</option>
									<option value="1">01b:2^15</option>
									<option value="2">10b:2^23</option>
									<option value="3">11b:2^31</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_host_tpp" class="btn btn-primary">Set</button>
								<button id="btn_get_host_tpp" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

                          
						<!--4.  B014.14 -->
						<tr>
							<td>
								TX PRBS Checker Enable
							</td>
							<td>
								<select id="host_tpge_status" style="width:200px; height:30px">
									<option value="0">0: Normal operation</option>
									<option value="1">1: PRBS mode</option>
								</select>	
							</td>

							<td>
								<button id="btn_set_host_tpge" class="btn btn-primary">Set</button>
								<button id="btn_get_host_tpge" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--5. B039-->
						<tr>
							<td>
								Count Host Lane PRBS Data Bit 
							</td>
							<td>
								<input id="host_chlpdb_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_host_chlpdb" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>
						
						<!--6. B630 -->
						<tr>
							<td>
								Host Lane 0 PRBS TX Error Count
							</td>
							<td>
								<input id="host_hl0pec_status" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_host_hl0pec" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<!--7. B01D.6 -->
						<!-- <tr>

							<td>
								TX_HOST_LOL
							</td>
							<td>
								<i id="host_tx_lol" class='glyphicon glyphicon-stop status_gray'></i>
							</td>

							<td>
								<button id="btn_get_host_tx_lol" class="btn btn-success pull-right">Get</button>
							</td>

						</tr> -->

						<tr>
							<td colspan="3">
								<button id="btn_ber_opt1" class="btn btn-primary">
									Module Loopback Enable
								</button>

								<button id="btn_ber_opt2" class="btn btn-primary">
									PRBS Checker Start
								</button>


								<button id="btn_ber_opt3" class="btn btn-primary">
									PRBS Checker Stop
								</button>

							</td>
						</tr>

						<tr>
							<td>
								Channel 1 Pre-fec BER
							</td>
							<td>
								<input id="host_channel_1_pre_fec_ber" type="text" style="width:200px;  height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_host_channel_1_pre_fec_ber" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>

						<tr>
							<td>
								Channel 2 pre-fec BER
							</td>
							<td>
								<input id="host_channel_2_pre_fec_ber" type="text" style="width:200px; height:40px; font-size:32" >		
							</td>

							<td>
								<button id="btn_get_host_channel_2_pre_fec_ber" class="btn btn-success pull-right">Get</button>
							</td>
						</tr>
					</table>

				  </div>	
			</div><!-- endof host-->
		</div>
		</div>
      </div>

      <div class="col-md-5">
		<h3 class="<?= $Debug?>">DDM</h3>
		<table class="table table-hover .table-responsive table-condensed <?= $Debug?>">
		<tr>
			<td width="45%" style="line-height: 32px">
				TX Power (dbm)
			</td>
			<td class="display_resp" width="20%">
				<span id="tx_power_text" style="font-size: 32">---</span>
			</td>

			<td>
				<input type="text" id="tx_power_val" style="width:100px; height:30px">
				<button id="btn_set_tx_power" class="btn btn-primary">Set</button>
			</td>
		</tr>
		<tr>
			<td style="line-height: 32px">
				RX Power (dbm)
			</td>
			<td class="display_resp">
				<span id="rx_power_text" style="font-size: 32">---</span>
			</td>
		</tr>

		<tr class="<?= $Debug?>">
			<td style="line-height: 32px">
				Siop (dbm)
			</td>
			<td class="display_resp">
				<span id="siop_text" style="font-size: 32">---</span>
			</td>
		</tr>

		<tr>
			<td style="line-height: 32px">
				Case Temperature (ºC)
			</td>
			<td class="display_resp">
				<span id="case_temp_text" style="font-size: 32">---</span>
			</td>
		</tr>

		<tr>
			<td style="line-height: 32px">
				Vcc (V)
			</td>
			<td class="display_resp">
				<span id="vcc_text" style="font-size: 32">---</span>
			</td>
		</tr>		

		<tr class="<?= $Debug?>">
			<td style="line-height: 32px">
				DSP Junction Temperature (ºC)
			</td>
			<td class="display_resp">
				<span id="dsp_junction_temp_text" style="font-size: 32">---</span>
			</td>
		</tr>

		<tr class="<?= $Debug?>">
			<td style="line-height: 32px">
				DSP Junction Avg Temperature (ºC)
			</td>
			<td class="display_resp">
				<span id="dsp_avg_temp_text" style="font-size: 32">---</span>
			</td>
		</tr>

		<tr>
			<td style="line-height: 32px" colspan="5">
				<button id="btn_get_ddm_values" class="btn btn-success pull-left">Get</button>
			</td>
		</tr>
		</table>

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

	

	</div>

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

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			//network size -----------------------------------------------------------------------
			//0.
			$("#btn_get_lpb").click(function(){
				console.log("btn_get_lpb...");
				url = "cgi/cgi_prbs.php?opt=btn_get_lpb";
				$.get(url, function(data, status){
					console.log(data);
					$('#lpb_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_lpb").click(function(){
				var lpb_status =  $("#lpb_status").val();
				console.log("btn_set_lpb...");
				url = "cgi/cgi_prbs.php?opt=btn_set_lpb" + "&lpb_status=" + lpb_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//1.
			$("#btn_get_tpge").click(function(){
				console.log("btn_get_tpge...");
				url = "cgi/cgi_prbs.php?opt=btn_get_tpge";
				$.get(url, function(data, status){
					console.log(data);
					$('#tpge_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_tpge").click(function(){
				var tpge_status =  $("#tpge_status").val();
				console.log("btn_set_tpge...");
				url = "cgi/cgi_prbs.php?opt=btn_set_tpge" + "&tpge_status=" + tpge_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			//2.
			$("#btn_get_tpp").click(function(){
				console.log("btn_get_tpp...");
				url = "cgi/cgi_prbs.php?opt=btn_get_tpp";
				$.get(url, function(data, status){
					console.log(data);
					$('#tpp_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_tpp").click(function(){
				var tpp_status =  $("#tpp_status").val();
				console.log("btn_set_tpp...");
				url = "cgi/cgi_prbs.php?opt=btn_set_tpp" + "&tpp_status=" + tpp_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			//3.
			$("#btn_get_rpce").click(function(){
				console.log("btn_get_rpce...");
				url = "cgi/cgi_prbs.php?opt=btn_get_rpce";
				$.get(url, function(data, status){
					console.log(data);
					$('#rpce_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_rpce").click(function(){
				var rpce_status =  $("#rpce_status").val();
				console.log("btn_set_rpce...");
				url = "cgi/cgi_prbs.php?opt=btn_set_rpce" + "&rpce_status=" + rpce_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//4.
			$("#btn_get_rpp").click(function(){
				console.log("btn_get_rpp...");
				url = "cgi/cgi_prbs.php?opt=btn_get_rpp";
				$.get(url, function(data, status){
					console.log(data);
					$('#rpp_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_rpp").click(function(){
				var rpp_status =  $("#rpp_status").val();
				console.log("btn_set_rpp...");
				url = "cgi/cgi_prbs.php?opt=btn_set_rpp" + "&rpp_status=" + rpp_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			//5.
			$("#btn_get_nlpdbc").click(function(){
				console.log("btn_get_nlpdbc...");
				url = "cgi/cgi_prbs.php?opt=btn_get_nlpdbc";
				$.get(url, function(data, status){
					console.log(data);
					$("#nlpdbc_status").val(data);
				});
			});

			//6.
			$("#btn_get_nlnprec").click(function(){
				console.log("btn_get_nlnprec...");
				url = "cgi/cgi_prbs.php?opt=btn_get_nlnprec";
				$.get(url, function(data, status){
					console.log(data);
					$("#nlnprec_status").val(data);
				});
			});

			//7.
			$("#btn_get_fcbcopi").click(function(){
				console.log("btn_get_fcbcopi...");
				url = "cgi/cgi_prbs.php?opt=btn_get_fcbcopi";
				$.get(url, function(data, status){
					console.log(data);
					$("#fcbcopi_status").val(data);
				});
			});

			//8.
			$("#btn_get_fuccopi").click(function(){
				console.log("btn_get_fuccopi...");
				url = "cgi/cgi_prbs.php?opt=btn_get_fuccopi";
				$.get(url, function(data, status){
					console.log(data);
					$("#fuccopi_status").val(data);
				});
			});

			//9.
			$("#btn_get_rx_lol").click(function(){
				console.log("btn_get_rx_lol...");
				url = "cgi/cgi_prbs.php?opt=btn_get_rx_lol";
				$.get(url, function(data, status){
					console.log(data);

					if(data == 1)
							$("#rx_net_lol").attr("class", "glyphicon glyphicon-stop status_red");
					else
							$("#rx_net_lol").attr("class", "glyphicon glyphicon-stop status_green");					
				});
			});

			//10.
			$("#btn_get_ber").click(function(){

				console.log("btn_get_ber...");
				url = "cgi/cgi_dsp.php?opt=set_api&cmdword=8,0,168,0,172,0,0,0&params_str=1,2,&position_str=6,0,4|6,6,2|&params_type_str=Choice|Choice|&cmd=Get%20Error%20Correction%20Statistics&params_multiply_factor_str=1|1|"

				$.get(url, function(data, status){
					console.log(data);
					stArr0 = data.split('BER:');
					strArr = stArr0[1].split('qAccCorrected0Count:');

					// $("#ber").val(strArr[0].replace( /^\s*/, ''));
					// $("#ber").val(jQuery.trim(strArr[0]));
					$("#ber").val($.trim(strArr[0]));
					 
					
				});

			});

			//11.
			$("#btn_start_ber").click(function(){
				$("#ber").val(0);
				console.log("btn_start_ber...");
				url ="cgi/cgi_dsp.php?opt=set_api&cmdword=8,0,70,0,4,0,0,0&params_str=1,0,&position_str=6,0,1|7,0,1|&params_type_str=Choice|Choice|&cmd=Set%20Traffic%20Performance%20Monitoring&params_multiply_factor_str=1|1|"
				$.get(url, function(data, status){
					console.log(data);
					$("#ber").val(0);
				});

			});


			//host size -----------------------------------------------------------------------
			//0.
			$("#btn_get_host_lpb").click(function(){
				console.log("btn_get_host_lpb...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_lpb";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_lpb_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_host_lpb").click(function(){
				var lpb_status =  $("#host_lpb_status").val();
				console.log("btn_set_host_lpb...");
				url = "cgi/cgi_prbs.php?opt=btn_set_host_lpb" + "&lpb_status=" + lpb_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//1.
			$("#btn_get_host_rpp").click(function(){
				console.log("btn_get_host_rpp...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_rpp";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_rpp_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_host_rpp").click(function(){
				var host_rpp_status =  $("#host_rpp_status").val();
				console.log("btn_set_host_rpp...");
				url = "cgi/cgi_prbs.php?opt=btn_set_host_rpp" + "&host_rpp_status=" + host_rpp_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//2.
			$("#btn_get_host_rpce").click(function(){
				console.log("btn_get_host_rpce...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_rpce";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_rpce_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_host_rpce").click(function(){
				var host_rpce_status =  $("#host_rpce_status").val();
				console.log("btn_set_host_rpce...");
				url = "cgi/cgi_prbs.php?opt=btn_set_host_rpce" + "&host_rpce_status=" + host_rpce_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			//3.
			$("#btn_get_host_tpp").click(function(){
				console.log("btn_get_host_tpp...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_tpp";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_tpp_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_host_tpp").click(function(){
				var host_tpp_status =  $("#host_tpp_status").val();
				console.log("btn_set_host_tpp...");
				url = "cgi/cgi_prbs.php?opt=btn_set_host_tpp" + "&host_tpp_status=" + host_tpp_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//4.
			$("#btn_get_host_tpge").click(function(){
				console.log("btn_get_host_tpge...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_tpge";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_tpge_status').val( data ).prop('selected',true);

				});
			});

			$("#btn_set_host_tpge").click(function(){
				var host_tpge_status =  $("#host_tpge_status").val();
				console.log("btn_set_host_tpge...");
				url = "cgi/cgi_prbs.php?opt=btn_set_host_tpge" + "&host_tpge_status=" + host_tpge_status;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//5.
			$("#btn_get_host_chlpdb").click(function(){
				console.log("btn_get_host_chlpdb...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_chlpdb";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_chlpdb_status').val( data ).prop('selected',true);

				});
			});

			//6.
			$("#btn_get_host_hl0pec").click(function(){
				console.log("btn_get_host_hl0pec...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_hl0pec";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_hl0pec_status').val( data ).prop('selected',true);

				});
			});

			//7.
			$("#btn_get_host_tx_lol").click(function(){
				console.log("btn_get_host_tx_lol...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_tx_lol";
				$.get(url, function(data, status){
					console.log(data);

					if(data == 1)
							$("#host_tx_lol").attr("class", "glyphicon glyphicon-stop status_red");
					else
							$("#host_tx_lol").attr("class", "glyphicon glyphicon-stop status_green");					
				});
			});


			$("#btn_get_host_channel_1_pre_fec_ber").click(function(){
				console.log("btn_get_host_channel_1_pre_fec_ber...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_channel_1_pre_fec_ber";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_channel_1_pre_fec_ber').val( data );
				});
			});

			$("#btn_get_host_channel_2_pre_fec_ber").click(function(){
				console.log("btn_get_host_channel_2_pre_fec_ber...");
				url = "cgi/cgi_prbs.php?opt=btn_get_host_channel_2_pre_fec_ber";
				$.get(url, function(data, status){
					console.log(data);
					$('#host_channel_2_pre_fec_ber').val( data );
				});
			});



			/**/
			$("#btn_ber_opt1").click(function(){
				console.log("btn_ber_opt1...");
				url = "cgi/cgi_prbs.php?opt=btn_ber_opt1";
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_ber_opt2").click(function(){
				console.log("btn_ber_opt2...");
				url = "cgi/cgi_prbs.php?opt=btn_ber_opt2";
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_ber_opt3").click(function(){
				console.log("btn_ber_opt3...");
				url = "cgi/cgi_prbs.php?opt=btn_ber_opt3";
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_pre_fec_ber").click(function(){
				console.log("btn_get_pre_fec_ber...");
				url = "cgi/cgi_prbs.php?opt=btn_get_pre_fec_ber";
				$.get(url, function(data, status){
					console.log(data);
					$('#pre_fec_ber').val( data );
				});
			});

			// ddm settins//////////////////////////////////////
			$("#btn_get_ddm_values").click(function(){
				console.log("btn_get_ddm_values...");
				url = "cgi/cgi_ddm.php?opt=btn_get_ddm_values";
				$.get(url, function(data, status){
					console.log(data);
					ret = data.split(',')
					$("#tx_power_text").html(ret[0]);
					$("#rx_power_text").html(ret[1]);
					$("#siop_text").html(ret[2]);
					$("#case_temp_text").html(ret[3]);
					$("#vcc_text").html(ret[4]);
					$("#dsp_junction_temp_text").html(ret[5]);
					$("#dsp_avg_temp_text").html(ret[6]);
				});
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