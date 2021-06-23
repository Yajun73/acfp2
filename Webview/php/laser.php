<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - Laser</title>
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
	  	
	  	<h3>Current Values</h3>
		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td>
					Frequency (THz)
				</td>
				<td width="40%" class="display_resp">
					<span id="itla_freq_text">---</span>
				</td>
			</tr>
			<tr>
				<td>
				    Current Carrier Frequency Offset (MHz)
				</td>
				<td width="40%" class="display_resp">
					<span id="itla_freq_offset_text">---</span>
				</td>
			</tr>
			<tr>
				<td>
					Power (dBm)
				</td>
				<td class="display_resp">
					<span id="itla_power_text">---</span>
				</td>
			</tr>

			<tr>
				<td>
					Temperature (ºC)
				</td>
				<td class="display_resp">
					<span id="itla_temp_text">---</span>
				</td>
			</tr>

			<tr>
				<td>
				</td>
				<td>
					<button id="btn_get_itla_current_values" class="btn btn-success pull-right">Refresh</button>
				</td>
			</tr>

		
		</table>

		<h3>Wavelength Control</h3>
		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td>
				Channel (No.)
				</td>
				<td>
					<input id="itla_settings_channel" type="text" style="width:120px; height:30px" >	
				</td>
				<td>
					<button id="btn_get_itla_settings_channel" class="btn btn-success">Get</button>
					&nbsp;
					<button id="btn_set_itla_settings_channel" class="btn btn-primary">Set</button>
				</td>
				<td>
				</td>
			</tr>

			<tr>
				<td>
				Fine Tune (MHz)
				</td>
				<td>
					<input id="itla_settings_fine_tune" type="text" style="width:120px; height:30px" >	
				</td>
				<td>
					<button id="btn_get_itla_settings_fine_tune" class="btn btn-success">Get</button>
					&nbsp;
					<button id="btn_set_itla_settings_fine_tune" class="btn btn-primary">Set</button>
				</td>
				<td>
				</td>
			</tr> 



			<tr>
				<td>
				Frequency (THz)
				</td>
				<td>
					<input id="laser_settings_freq" type="text" style="width:120px; height:30px" >	
				</td>
				<td>
					<button id="btn_set_laser_settings_freq" class="btn btn-primary">Set</button>
				</td>
				<td>
				</td>
			</tr>


						
		</table>


<!-- 		<h3>CW Control</h3>
		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td>
				CW Mode
				</td>
				<td>
					<button id="btn_set_cw_mode" class="btn btn-primary">Set</button>
				</td>
			</tr>

			<tr>
				<td>
				Normal Mode
				</td>
				<td>
					<button id="btn_set_normal_mode" class="btn btn-primary">Set</button>
				</td>
			</tr> 

						
		</table> -->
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


			$("#btn_get_itla_current_values").click(function(){
				console.log("btn_get_itla_current_values...");
				url = "cgi/cgi_itla.php?opt=btn_get_itla_current_values";
				$.get(url, function(data, status){
					console.log(data);
					ret = data.split(',')
					$("#itla_freq_text").html(ret[0]);
					$("#itla_power_text").html(ret[1]);
					$("#itla_temp_text").html(ret[2]);
					$("#itla_freq_offset_text").html(ret[3]);
				});
			});			

			/* Wavelength Control settings */

			$("#btn_get_itla_settings_grid").click(function(){
				console.log("btn_get_itla_settings_grid...");
				url = "cgi/cgi_itla.php?opt=btn_get_itla_settings_grid";
				$.get(url, function(data, status){
					console.log(data);
					$("#itla_settings_grid").val(data);
				});
			});
			$("#btn_set_itla_settings_grid").click(function(){
				var itla_settings_grid =  $("#itla_settings_grid").val();
				console.log("btn_set_itla_settings_grid...");
				url = "cgi/cgi_itla.php?opt=btn_set_itla_settings_grid" + "&itla_settings_grid=" + itla_settings_grid;
				$.get(url, function(data, status){
					console.log(data);
				});
			});
			$("#btn_get_itla_settings_channel").click(function(){
				console.log("btn_get_itla_settings_channel...");
				url = "cgi/cgi_itla.php?opt=btn_get_itla_settings_channel";
				$.get(url, function(data, status){
					console.log(data);
					$("#itla_settings_channel").val(data);
				});
			});
			$("#btn_set_itla_settings_channel").click(function(){
				var itla_settings_channel =  $("#itla_settings_channel").val();
				console.log("btn_set_itla_settings_channel...");
				url = "cgi/cgi_itla.php?opt=btn_set_itla_settings_channel" + "&itla_settings_channel=" + itla_settings_channel;
				$.get(url, function(data, status){
					console.log(data);
				});
			});
			$("#btn_get_itla_settings_fine_tune").click(function(){
				console.log("btn_get_itla_settings_fine_tune...");
				url = "cgi/cgi_itla.php?opt=btn_get_itla_settings_fine_tune";
				$.get(url, function(data, status){
					console.log(data);
					$("#itla_settings_fine_tune").val(data);
				});
			});
			$("#btn_set_itla_settings_fine_tune").click(function(){
				var itla_settings_fine_tune =  $("#itla_settings_fine_tune").val();
				console.log("btn_set_itla_settings_fine_tune...");
				url = "cgi/cgi_itla.php?opt=btn_set_itla_settings_fine_tune" + "&itla_settings_fine_tune=" + itla_settings_fine_tune;
				$.get(url, function(data, status){
					console.log(data);
				});
			});	

			$("#btn_set_laser_settings_freq").click(function(){
				var laser_settings_freq =  $("#laser_settings_freq").val();
				console.log("btn_set_laser_settings_freq...");
				url = "cgi/cgi_itla.php?opt=btn_set_laser_settings_freq" + "&laser_settings_freq=" + laser_settings_freq;
				$.get(url, function(data, status){
					console.log(data);
				});
			});	

			
			/* CW Control */
			$("#btn_set_cw_mode").click(function(){
				console.log("btn_set_cw_mode...");
				$("#btn_set_cw_mode").attr("disabled",true);
				url = "cgi/cgi_itla.php?opt=btn_set_cw_mode";
				$.get(url, function(data, status){
					$("#btn_set_cw_mode").attr("disabled",false);
					console.log(data);
				});
			});
			$("#btn_set_normal_mode").click(function(){
				console.log("btn_set_normal_mode...");
				$("#btn_set_normal_mode").attr("disabled",true);
				url = "cgi/cgi_itla.php?opt=btn_set_normal_mode";
				$.get(url, function(data, status){
					$("#btn_set_normal_mode").attr("disabled",false);
					console.log(data);
				});
			});

		});
	</script>

</body>
</html>