<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - ABC</title>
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
	<div class="col-md-3">

		<table class="table table-hover .table-responsive table-condensed">
			<tr>
				<td>
					ABC State
				</td>
				<td class="display_abc_state">
					<span id="abc_state_txt">---</span>
				</td>
			</tr>

			<tr>
				<td>
					ABC Command
				</td>
				<td>
					<select id="abc_set_p1" style="width:160px; height:30px">
						<option value="0">stop</option>
						<option value="1">restart</option>
						<option value="2">run</option>
					</select>	
				</td>
			</tr>

			<tr>
				<td colspan=3>
					<button id="btn_set_abc_command" class="btn btn-primary">Set</button>
				</td>
			</tr>
				
		</table>

	</div>

	<div class="col-md-9">

	  <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">XI</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_xi_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_xi" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_xi_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_xi" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>
	  <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">XQ</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_xq_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_xq" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_xq_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_xq" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>
	 
	  <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">XP</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_xp_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_xp" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_xp_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_xp" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>
	  <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">YI</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_yi_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_yi" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_yi_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_yi" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>

	   <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">YQ</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_yq_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_yq" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_yq_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_yq" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>

	  <div class="col-md-4">
	  	<div class="panel panel-default">
		  <div class="panel-heading">YP</div>
			<table class="table table-condensed">
			<tr>
				<td width="30%">Setting</td>
				<td>
					<input id="abc_yp_setting_p1" type="text" style="width:120px; height:30px">	
				</td>
				<td>
					<button id="btn_set_abc_setting_yp" class="btn btn-primary">Set</button>
				</td>
			</tr>
			<tr>
				<td width="30%">Dither</td>
				<td>
					<select id="abc_yp_set_dether" style="width:120px; height:30px">
						<option value="0">no dither</option>
						<option value="1">2.8k</option>
						<option value="2">4.2k</option>
						<option value="3">7k</option>
					</select>	
				</td>
				<td>
					<button id="btn_set_abc_dether_yp" class="btn btn-primary">Set</button>
				</td>
			</tr>
			</table>	
		</div>
	  </div>



	</div>
	</div>

	<!-- // ------------------------------>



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

		

		});
	</script>

</body>
</html>