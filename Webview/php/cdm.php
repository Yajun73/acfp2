<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - CDM</title>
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

	  <div class="col-md-9">
	  	<h3>CDM</h3>
		<table class="table table-hover .table-responsive table-condensed">
		<tr>
			<td>
			Power
			</td>
			<td class="display_resp">
			<span id="power_txt">---</span>
			</td>
			<td>
			<!--
			<button id="btn_get_power" class="btn btn-success">Get</button>
			-->
			</td>
			<td>
			<select id="power_set_p1" style="width:80px; height:30px">
				<option value="0">off</option>
				<option value="1">on</option>
			</select>	
			<button id="btn_set_power" class="btn btn-primary">Set</button>
			</td>
		</tr>
		</table>


	  	<h3>Driver</h3>
		<table class="table table-hover .table-responsive table-condensed">
		<tr>
			<td>
				Reg
			</td>
			<td width="15%" class="display_resp">
				<span id="reg_txt">---</span>
			</td>
			<td>Register
				<input id="reg_p1" type="text" style="width:160px; height:30px" placeholder="">
			</td>
			<td>
				<button id="btn_get_reg" class="btn btn-success">Get</button>
				<button id="btn_set_reg" class="btn btn-primary">Set</button>
			</td>
		</tr>

		<tr>
			<td>
				Peak Detector
			</td>
			
			<td class="display_resp">
				<span style="color:#ccc">CH0</span>&nbsp;&nbsp;
				<span  id="peak_detector_txt0" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH1</span>&nbsp;&nbsp;
				<span  id="peak_detector_txt1" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH2</span>&nbsp;&nbsp;
				<span  id="peak_detector_txt2" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH3</span>&nbsp;&nbsp;
				<span  id="peak_detector_txt3" style="line-height: 32px">---</span><br>
			</td>

			<td>
				<!-- CH -->
				<select id="peak_detector_get_p1" style="width:80px; height:30px" class="hide">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>
				<button id="btn_get_peak_detector" class="btn btn-success">Get</button>
			</td>

			<td>
			</td>
		</tr>

		<tr>
			<td>
				Gain
			</td>
			
			<td class="display_resp">
				<span style="color:#ccc">CH0</span>&nbsp;&nbsp;
				<span  id="gain_txt0" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH1</span>&nbsp;&nbsp;
				<span  id="gain_txt1" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH2</span>&nbsp;&nbsp;
				<span  id="gain_txt2" style="line-height: 32px">---</span><br>
				<span style="color:#ccc">CH3</span>&nbsp;&nbsp;
				<span  id="gain_txt3" style="line-height: 32px">---</span><br>

			</td>

			<td>
				<!-- CH -->
				<select id="gain_get_p1" style="width:80px; height:30px" class="hide">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>
				<button id="btn_get_gain" class="btn btn-success">Get</button>
			</td>

			<td>
<!-- 				CH
				<select id="gain_set_p0" style="width:80px; height:30px">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>	
				&nbsp;&nbsp;&nbsp;&nbsp;
				Gain -->

				<input id="gain_set_p0" type="text" style="width:120px; height:30px" placeholder="CH0">
				<button id="btn_set_gain" class="btn btn-primary">Set</button>
				<br>
				<input id="gain_set_p1" type="text" style="width:120px; height:30px" placeholder="CH1">
				<br>
				<input id="gain_set_p2" type="text" style="width:120px; height:30px" placeholder="CH2">
				<br>
				<input id="gain_set_p3" type="text" style="width:120px; height:30px" placeholder="CH3">
				<br>
				
			</td>
		</tr>


		<tr>
			<td>
				Pkctl
			</td>
			
			<td class="display_resp">
				<span  id="pkctl_txt" style="line-height: 32px">---</span><br>
			</td>

			<td>
				CH
				<select id="pkctl_get_p1" style="width:80px; height:30px">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>
				<button id="btn_get_pkctl" class="btn btn-success">Get</button>
			</td>

			<td>
				CH
				<select id="pkctl_set_p1" style="width:80px; height:30px">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>	
				&nbsp;&nbsp;&nbsp;&nbsp;
				Pkctrl
				<input id="pkctl_set_p2" type="text" style="width:80px; height:30px" placeholder="">
				<button id="btn_set_pkctl" class="btn btn-primary">Set</button>
			</td>
		</tr>

		<tr>
			<td>
				Squelch
			</td>
			
			<td class="display_resp">
				<span  id="squelch_txt" style="line-height: 32px">---</span><br>
			</td>

			<td>
				CH
				<select id="squelch_get_p1" style="width:80px; height:30px">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>
				<button id="btn_get_squelch" class="btn btn-success">Get</button>
			</td>

			<td>
				CH
				<select id="squelch_set_p1" style="width:80px; height:30px">
					<option value="0">0</option>
					<option value="1">1</option>
					<option value="2">2</option>
					<option value="3">3</option>
				</select>	
				&nbsp;&nbsp;&nbsp;&nbsp;
				Value
				<select id="squelch_set_p2" style="width:80px; height:30px">
					<option value="0">false</option>
					<option value="1">true</option>
				</select>	
				<button id="btn_set_squelch" class="btn btn-primary">Set</button>
			</td>
		</tr>


		<tr>
			<td>
				Squelch_all
			</td>
			
			<td class="display_resp">
				<span  id="squelch_all_txt" style="line-height: 32px">---</span><br>
			</td>

			<td>
				<button id="btn_get_squelch_all" class="btn btn-success">Get</button>
			</td>

			<td>
				Value
				<select id="squelch_all_set_p1" style="width:80px; height:30px">
					<option value="0">false</option>
					<option value="1">true</option>
				</select>	
				<button id="btn_set_squelch_all" class="btn btn-primary">Set</button>
			</td>
		</tr>

		</table>

	  	<h3>Tec</h3>
		<table class="table table-hover .table-responsive table-condensed">
		<tr>
			<td>
			Target
			</td>
			<td class="display_resp">
			<span id="target_txt">---</span>
			</td>
			<td>
			<button id="btn_get_tartget" class="btn btn-success">Get</button>
			</td>
			<td>
			<input type="text" id="target_set_p1" style="width:80px; height:30px">
			<button id="btn_set_tartget" class="btn btn-primary">Set</button>
			</td>
		</tr>

		<tr>
			<td>
			Service
			</td>
			<td class="display_resp">
			<span id="service_txt">---</span>
			</td>
			<td>
			<button id="btn_get_service" class="btn btn-success">Get</button>
			</td>
			<td>
			<select id="service_set_p1" style="width:80px; height:30px">
				<option value="0">no</option>
				<option value="1">yes</option>
			</select>	
			<button id="btn_set_service" class="btn btn-primary">Set</button>
			</td>
		</tr>

		<tr>
			<td>
			Temperature  
			</td>
			<td class="display_resp">
			<span id="temperature_txt">---</span>
			</td>
			<td>
			<button id="btn_get_temperature" class="btn btn-success">Get</button>
			</td>
			<td>
			</td>
		</tr>

		</table>
	  </div>

	  <div class="col-md-3">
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

			$("#btn_get_tartget").click(function(){
				console.log("btn_get_tartget...");
				url = "cgi/cgi_cdm.php?opt=btn_get_tartget";
				$.get(url, function(data, status){
					console.log(data);
					$("#target_txt").html(data);
				});
			});

			$("#btn_set_tartget").click(function(){
				var target_set_p1 =  $("#target_set_p1").val();

				console.log("btn_set_tartget...");
				url = "cgi/cgi_cdm.php?opt=btn_set_tartget" + "&target_set_p1=" + target_set_p1;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_service").click(function(){
				console.log("btn_get_service...");
				url = "cgi/cgi_cdm.php?opt=btn_get_service";
				$.get(url, function(data, status){
					console.log(data);
					$("#service_txt").html(data);
				});
			});

			$("#btn_set_service").click(function(){
				var service_set_p1 =  $("#service_set_p1").val();

				console.log("btn_set_service...");
				url = "cgi/cgi_cdm.php?opt=btn_set_service" + "&service_set_p1=" + service_set_p1;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_reg").click(function(){
				console.log("btn_get_reg...");
				var reg_p1 =  $("#reg_p1").val();

				url = "cgi/cgi_cdm.php?opt=btn_get_reg" + "&reg_p1=" + reg_p1;
				$.get(url, function(data, status){
					console.log(data);
					$("#reg_txt").html(data);
				});
			});

			$("#btn_set_reg").click(function(){
				var reg_p1 =  $("#reg_p1").val();

				console.log("btn_set_reg...");
				url = "cgi/cgi_cdm.php?opt=btn_set_reg" + "&reg_p1=" + reg_p1;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			// $("#btn_get_power").click(function(){
			// 	console.log("btn_get_power...");
			// 	url = "cgi/cgi_cdm.php?opt=btn_get_power";
			// 	$.get(url, function(data, status){
			// 		console.log(data);
			// 		$("#power_txt").html(data);
			// 	});
			// });

			$("#btn_set_power").click(function(){
				var power_set_p1 =  $("#power_set_p1").val();

				console.log("btn_set_power...");
				url = "cgi/cgi_cdm.php?opt=btn_set_power" + "&power_set_p1=" + power_set_p1;
				$.get(url, function(data, status){
					console.log(data);
					if(data == 'power on')
						$("#power_txt").html('ON');
					else
						$("#power_txt").html('OFF');
				});
			});


			$("#btn_get_peak_detector").click(function(){
				console.log("btn_get_peak_detector...");
				var peak_detector_get_p1 =  $("#peak_detector_get_p1").val();

				url = "cgi/cgi_cdm.php?opt=btn_get_peak_detector" + "&peak_detector_get_p1=" + peak_detector_get_p1;
				$.get(url, function(data, status){
					console.log(data);
					// $("#peak_detector_txt").html(data);
					d = data.split(',');
					$("#peak_detector_txt0").html(d[0]);
					$("#peak_detector_txt1").html(d[1]);
					$("#peak_detector_txt2").html(d[2]);
					$("#peak_detector_txt3").html(d[3]);
				});
			});


			$("#btn_get_gain").click(function(){
				var gain_get_p1 =  $("#gain_get_p1").val();
				console.log("btn_get_gain...");
				url = "cgi/cgi_cdm.php?opt=btn_get_gain"+ "&gain_get_p1=" + gain_get_p1;
				$.get(url, function(data, status){
					console.log(data);
					// $("#gain_txt").html(data);
					d = data.split(',');
					$("#gain_txt0").html(d[0]);
					$("#gain_txt1").html(d[1]);
					$("#gain_txt2").html(d[2]);
					$("#gain_txt3").html(d[3]);
				});
			});

			$("#btn_set_gain").click(function(){
				var gain_set_p0 =  $("#gain_set_p0").val();
				var gain_set_p1 =  $("#gain_set_p1").val();
				var gain_set_p2 =  $("#gain_set_p2").val();
				var gain_set_p3 =  $("#gain_set_p3").val();

				console.log("btn_set_gain...");
				url = "cgi/cgi_cdm.php?opt=btn_set_gain" + "&gain_set_p0=" + gain_set_p0 + "&gain_set_p1=" + gain_set_p1 + "&gain_set_p2=" + gain_set_p2 + "&gain_set_p3=" + gain_set_p3;

				$.get(url, function(data, status){
					console.log(data);
				});
			});


			$("#btn_get_pkctl").click(function(){
				var pkctl_get_p1 =  $("#pkctl_get_p1").val();
				console.log("btn_get_pkctl...");
				url = "cgi/cgi_cdm.php?opt=btn_get_pkctl"+ "&pkctl_get_p1=" + pkctl_get_p1;
				$.get(url, function(data, status){
					console.log(data);
					$("#pkctl_txt").html(data);
				});
			});

			$("#btn_set_pkctl").click(function(){
				var pkctl_set_p1 =  $("#pkctl_set_p1").val();
				var pkctl_set_p2 =  $("#pkctl_set_p2").val();
				console.log("btn_set_pkctl...");
				url = "cgi/cgi_cdm.php?opt=btn_set_pkctl" + "&pkctl_set_p1=" + pkctl_set_p1 + "&pkctl_set_p2=" + pkctl_set_p2;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_squelch").click(function(){
				var squelch_get_p1 =  $("#squelch_get_p1").val();
				console.log("btn_get_squelch...");
				url = "cgi/cgi_cdm.php?opt=btn_get_squelch"+ "&squelch_get_p1=" + squelch_get_p1;
				$.get(url, function(data, status){
					console.log(data);
					$("#squelch_txt").html(data);
				});
			});

			$("#btn_set_squelch").click(function(){
				var squelch_set_p1 =  $("#squelch_set_p1").val();
				var squelch_set_p2 =  $("#squelch_set_p2").val();
				console.log("btn_set_squelch...");
				url = "cgi/cgi_cdm.php?opt=btn_set_squelch" + "&squelch_set_p1=" + squelch_set_p1 + "&squelch_set_p2=" + squelch_set_p2;
				$.get(url, function(data, status){
					console.log(data);
				});
			});
			

			$("#btn_get_squelch_all").click(function(){
				console.log("btn_get_squelch_all...");
				url = "cgi/cgi_cdm.php?opt=btn_get_squelch_all";
				$.get(url, function(data, status){
					console.log(data);
					$("#squelch_all_txt").html(data);
				});
			});

			$("#btn_set_squelch_all").click(function(){
				var squelch_all_set_p1 =  $("#squelch_all_set_p1").val();
				console.log("btn_set_squelch_all...");
				url = "cgi/cgi_cdm.php?opt=btn_set_squelch_all" + "&squelch_all_set_p1=" + squelch_all_set_p1;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_temperature").click(function(){
				console.log("btn_get_temperature...");
				url = "cgi/cgi_cdm.php?opt=btn_get_temperature";
				$.get(url, function(data, status){
					console.log(data);
					$("#temperature_txt").html(data);
				});
			});

		});
	</script>

</body>
</html>