<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/toastr.min.css" rel="stylesheet">

	<title>Host</title>
</head>
<?php
	$pin_items = [
		// 'MOD_RST'		=> 1,
		// 'TX_DIS'		=> 1,
		// 'MOD_LOPWR'		=> 1,
		// 'PRG_CNTL1'		=> 1,
		// 'PRG_CNTL2'		=> 1,
		// 'PRG_CNTL3'		=> 1,
		// 'RX_LOS'		=> 1,
		// 'MOD_ABS'		=> 1,
		// 'GLB_ALRM'		=> 1,
		// 'PRG_ALRM1'		=> 1,
		// 'PRG_ALRM2'		=> 1,
		// 'PRG_ALRM3'		=> 1
		'MRST'		=> 1,
		'TXD'		=> 1,
		'LPW'		=> 1,
		'PCNTL1'	=> 1,
		'PCNTL2'	=> 1,
		'PCNTL3'	=> 1,
		'RXLOS'		=> 0,
		'MABS'		=> 0,
		'GALRM'		=> 0,
		'PALRM1'	=> 0,
		'PALRM2'	=> 0,
		'PALRM3'	=> 0
	];
?>
<body>

	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>

	<div class="row">
		<div id="myTabs">
		<!-- Nav tabs -->
		<ul class="nav nav-tabs" role="tablist">
			<li role="presentation" class="active"><a href="#power" aria-controls="power" role="tab" data-toggle="tab">Power</a></li>
			<li role="presentation"><a href="#mdio" aria-controls="mdio" role="tab" data-toggle="tab" class=" <?=$Debug?>">MDIO</a></li>
			<li role="presentation"><a href="#msapin" aria-controls="msapin" role="tab" data-toggle="tab">MSA Pin</a></li>
			<li role="presentation" class ="<?=$Debug?>"> <a href="#other" aria-controls="other" role="tab" data-toggle="tab">Other</a></li>
		</ul>

		<!-- Tab panes -->
		<div class="tab-content">
			<!-- power setting begin-->
			<div role="tabpanel" class="tab-pane active" id="power">
			<div>
				<div class="col-md-8">
					<span class="pull-left" style="font-size:15px;color:#ccc;line-height:42px">> Module Power Control and Monitor</span>
						<table class="table table-hover .table-responsive table-condensed">
						<tr>
							<td width=20%>
								CFPV
							</td>
							<td>
								<select id="cfpv_get_p1" style="width:160px; height:30px" class='hide'>
									<option value="-gvcc">CFP2 Vcc (V)</option>
									<option value="-ghost">HOST VCC (V)</option>
									<option value="-gmdio">MDIO voltage (V)</option>
									<option value="-g5v5">5v5</option>
								</select>		
							</td>

							<td width="18%" class="display_resp">
								<span class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">cfp</span>
								<span  id="cfpv-gvcc" style="line-height: 32px">---</span><br>

								<span  class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">host</span>
								<span  id="cfpv-ghost" style="line-height: 32px">---</span><br>

								<span  class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">mdio</span>
								<span  id="cfpv-gmdio" style="line-height: 32px">---</span><br>

								<span  class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">5v5</span>
								<span  id="cfpv-g5v5" style="line-height: 32px">---</span>
							</td>
							<td>
								<button id="btn_get_cfpv" class="btn btn-success">Get</button>
							</td>
							<td>
								<input type="text" id="cfpv_set_p1" style="width:160px; height:30px">V
								<button id="btn_set_cfpv" class="btn btn-primary">Set</button>
							</td>
						</tr>
						<tr>
							<td>
								CFPI
							</td>

							<td>
								<select id="cfpi_get_p1" style="width:160px; height:30px">
									<option value="-g">CFP2 current</option>
								</select>		
							</td>

							<td class="display_resp">
								<span id="cfpi_txt">---</span>
							</td>
							<td>
								<button id="btn_get_cfpi" class="btn btn-success">Get</button>
							</td>
							<td>
							</td>
						</tr>
						<tr>
							<td>
								CFPPWR
							</td>

							<td>
								<select id="cfpwr_get_p1" style="width:160px; height:30px">
									<option value="-g">CFP2 power</option>
								</select>		
							</td>

							<td class="display_resp">
								<span id="cfpwr_txt">---</span>
							</td>
							<td>
								<button id="btn_get_cfpwr" class="btn btn-success">Get</button>
							</td>
							<td>
							</td>
						</tr>
						<tr class = "hide">
							<td>
								CFP Current Safety Threshold
							</td>
							<td></td>
							<td class="display_resp">
								<span id="cfpip_txt">---</span>
							</td>
							<td>
								<button id="btn_get_cfpip" class="btn btn-success">Get</button>
							</td>
							<td>
								<input type="text" id="cfpip_set_p1" style="width:160px; height:30px">A
								<button id="btn_set_cfpip" class="btn btn-primary">Set</button>
							</td>
						</tr>
						<tr>
							<td>
								CFP2 PWR ON/OFF
							</td>
							<td>
							</td>
							<td class="display_resp">
								<span id="cfpwroff_txt">---</span>
							</td>
							<td>
								<button id="btn_get_cfpwroff" class="btn btn-success">Get</button>
							</td>
							<td>
								<select id="cfpwroff_set_p1" style="width:160px; height:30px">
									<option value="1">Off</option>
									<option value="0">On</option>
								</select>&nbsp &nbsp
									
								<button id="btn_set_cfpwroff" class="btn btn-primary">Set</button>
							</td>
						</tr>
						</table>


					<span class="pull-left" style="font-size:15px;color:#ccc;line-height:42px">> Set/get fan rate percent</span>
						<table class="table table-hover .table-responsive table-condensed">
						<tr>
							<td width=20%>
								Fan Rate (0~100)
							</td>
							<td width=20%>
								<input type="number"  max="100" min="0" step="5" id="fan_rate_p1" style="width:160px; height:30px">
							</td>

							<td width="20%" class="display_resp">
								<span  id="fan_rate_txt" style="line-height: 32px">---</span><br>
							</td>
							<td>
								<button id="btn_get_fan_rate" class="btn btn-success">Get</button>
								<button id="btn_set_fan_rate" class="btn btn-primary">Set</button>
							</td>
						</tr>
					</table>

				</div>
				
				<div class="col-md-4">
				</div>
			</div>
			</div>
			<!-- power setting end-->

			<div role="tabpanel" class="tab-pane" id="mdio">			
				<div>
				<div class="col-md-8">
					<span class="pull-left" style="font-size:15px;color:#ccc;line-height:42px">> Module MDIO</span>
						<table class="table table-hover .table-responsive table-condensed">
						<tr>
							<td width=24%>
								MDIO Port Address
							</td>

							<td>
								<select id="mdd_p1" style="width:160px; height:30px">
									<option value="1">1</option>
									<option value="2">2</option>
									<option value="3">3</option>
									<option value="4">4</option>
									<option value="5">5</option>
									<option value="6">6</option>
									<option value="7">7</option>
								</select>	

							</td>

							<td width="15%" class="display_resp">
								<span id="mdd_txt">---</span>
							</td>
							<td>
								<button id="btn_get_mdd" class="btn btn-success">Get</button>
								<button id="btn_set_mdd" class="btn btn-primary">Set</button>
							</td>
							<td>
							</td>
						</tr>

					<!--
						<tr>
							<td>
								MDDA
							</td>

							<td>
								<input id="mdda_p1" type="text" style="width:160px; height:30px" placeholder="device address(hex)">	
							</td>

							<td class="display_resp">
								<span id="mdda_txt">---</span>
							</td>
							<td>
								<button id="btn_get_mdda" class="btn btn-success">Get</button>
								<button id="btn_set_mdda" class="btn btn-primary">Set</button>
							</td>
							<td>
							</td>
						</tr>
					-->

						<tr>
							<td>
								MDIO Test
							</td>
							<td>
								<input id="mdio_p1" type="text" style="width:160px; height:30px" placeholder="register">	
								<input id="mdio_p2" type="text" style="width:160px; height:30px" placeholder="value">	
							</td>
							<td class="display_resp">
								<span id="mdio_txt">---</span>
							</td>
							<td>
								<button id="btn_get_mdio" class="btn btn-success">Get</button>
								<button id="btn_set_mdio" class="btn btn-primary">Set</button>
							</td>
							<td>
							</td>
						</tr>

						<!--
						<tr>
							<td>
								MDA
							</td>
							<td>
								<input id="mda_p1" type="text" style="width:160px; height:30px" placeholder="register address">	
							</td>
							<td class="display_resp">
								<span id="mda_txt">---</span>
							</td>
							<td>
								<button id="btn_set_mda" class="btn btn-primary">Set</button>
							</td>
							<td>
							</td>
						</tr>
					    -->

						<tr>
							<td>
								MDIO Speed
							</td>
							<td>
								<select id="mds_p1" style="width:160px; height:30px">
									<option value="0">1.125 MHz</option>
									<option value="1">2.25 MHz</option>
									<option value="2">4.5 MHz</option>
								<!--
									<option value="3">0.56 MHz</option>
									<option value="4">0.28 MHz</option>
									<option value="5">9 MHz</option>
									<option value="6">18 MHz</option>
									<option value="7">36 MHz</option>
								-->
								</select>	
							</td>
							<td class="display_resp">
								<span id="mds_txt">---</span>
							</td>
							<td>
								<button id="btn_get_mds" class="btn btn-success">Get</button>
								<button id="btn_set_mds" class="btn btn-primary">Set</button>
							</td>
							<td>
							</td>
						</tr>
						</table>

					</div>
				</div>
			</div>

			<div role="tabpanel" class="tab-pane" id="msapin">
				<div>
				<div class="col-md-4">
					<span class="pull-left" style="font-size:15px;color:#ccc;line-height:42px">> Module MSA Pin Control and Monitor</span>
					<table class="table table-hover table-condensed">
						<tr>
							<td width="35%">
								Current State
							</td>
							<td>
								<span id="curr_state_txt">
									---
								</span>
							</td>
						</tr>	
								<?php 
									foreach ($pin_items as $key => $value) {
								?>
									<tr>
										<td width="60%">
											<?php echo $key; ?>
										</td>
										<td>
											<span id="<?php echo 'pin_'. $key ?>">
											</span>
											<?php if($value ==1) {?>
											&nbsp;&nbsp;&nbsp;&nbsp;
											<input  name = "cb_abc" onclick="cb_pin_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_pin_'. $key ?>" type="checkbox">
											<?php } ?>
										</td>
									</tr>
								<?php
									}
								?>
								<tr>
									<td colspan="2">
										<button class="btn btn-success" id="btn_get_msapin">
										Get
										<i id="btn_get_msapin_loading" class="fa fa-refresh fa-spin fa-fw"></i>
										</button>
									</td>
								</tr>
							</table>
				</div>
	
				<div class="col-md-8 <?= $Debug ?>">
					<br>
					<button class="btn btn-primary" id="write_password">Set Password</button>
					<br><br>
					<span style='font-size:14px; color:#ccc'><i class="glyphicon glyphicon-info-sign"></i>&nbsp;&nbsp; Write register 0xb000 = 0x8765, write register 0xb001 = 0x4321.</span>
				</div>


			</div>
			</div>


			<div role="tabpanel" class="tab-pane" id="other">
			<div>
				<div class="col-md-9">
					<span class="pull-left" style="font-size:15px;color:#ccc;line-height:42px">> Other Control And Monitor</span>
						<table class="table table-hover .table-responsive table-condensed">
						<tr>
							<td width=15%>
								PCBATEMP
							</td>

							<td>
								<select id="pcbatemp_get_p1" style="width:200px; height:30px">
									<option value="-gt1">PCBA temperature1</option>
									<option value="-gt2">PCBA temperature2</option>
									<option value="-gt3">PCBA temperature3</option>
								</select>		
							</td>

							<td width="15%" class="display_resp">
								<span class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">t1</span>
								<span  id="pcbatemp-gt1" style="line-height: 32px">---</span><br>

								<span class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">t2</span>
								<span  id="pcbatemp-gt2" style="line-height: 32px">---</span><br>

								<span class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">t3</span>
								<span  id="pcbatemp-gt3" style="line-height: 32px">---</span><br>
							</td>
							<td>
								<button id="btn_get_pcbatemp" class="btn btn-success">Get</button>
							</td>
							<td>
							</td>
						</tr>
						
						<tr class="<?=$Debug?>">
							<td>
								JLINK
							</td>
							<td></td>
							<td class="display_resp">
								<span id="jlink_txt">---</span>
							</td>
							<td>
								<button id="btn_get_jlink" class="btn btn-success">Get</button>
							</td>
							<td>
								<select id="jlink_set_p1" style="width:160px; height:30px">
									<option value="1">mcu1</option>
									<option value="2">mcu2</option>
								</select>	
								<button id="btn_set_jlink" class="btn btn-primary">Set</button>
							</td>
						</tr>

						<tr class="<?=$Debug?>">
							<td>
								BMSET
							</td>
							<td>
								<select id="bmset_get_p1" style="width:160px; height:30px">
									<option value="1">mcu1</option>
									<option value="2">mcu2</option>
								</select>	
							</td>
							<td class="display_resp">
								<span class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">mcu1</span>
								<span  id="bmset-mcu1" style="line-height: 32px">---</span><br>

								<span  class="pull-right" style="color:#aaa; line-height: 32px; font-size:14px">mcu2</span>
								<span  id="bmset-mcu2" style="line-height: 32px">---</span>
							</td>
							<td>
								<button id="btn_get_bmset" class="btn btn-success">Get</button>
							</td>
							<td>
								<select id="bmset_set_p1" style="width:160px; height:30px">
									<option value="1">mcu1</option>
									<option value="2">mcu2</option>
								</select>	

								<select id="bmset_set_p2" style="width:160px; height:30px">
									<option value="0">low</option>
									<option value="1">hight</option>
								</select>	
								<button id="btn_set_bmset" class="btn btn-primary">Set</button>
							</td>
						</tr>
						
						</table>
				</div>
				
				<div class="col-md-3">
				</div>
			</div>
			</div>
		</div>
		</div>
	</div>


	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/toastr.min.js"></script>	

	<script type="text/javascript">

	toastr.options = {
		  "closeButton": false,
		  "debug": false,
		  "newestOnTop": false,
		  "progressBar": false,
		  "positionClass": "toast-top-center",
		  "preventDuplicates": false,
		  "onclick": null,
		  // "showDuration": "300",
		  // "hideDuration": "1000",
		  // "timeOut": "5000",
		  // "extendedTimeOut": "1000",
		  "showEasing": "swing",
		  "hideEasing": "linear",
		  "showMethod": "fadeIn",
		  "hideMethod": "fadeOut"
		};	
				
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

	function cb_pin_evt(idx)
	{
		if ($("#cb_pin_"+ idx).is(':checked')) 
			val = 1;
		else
			val = 0;
		//alert(idx + ": " +val);

		$.post("cgi/cgi_host.php?opt=set_msapin",
		{
			idx:idx,
			val:val
		},
		    function(data,status){
			console.log("data: " + data);
			$("#pin_" + idx).html(val);
		});
	}
	function curr_state_txt_get(){
		url = "cgi/cgi_host.php?opt=curr_state_txt_get";
		$.get(url, function(data, status){
			console.log(data);
			$("#curr_state_txt").html(data);
		});
	}
	$(document).ready(function(){
		check_connect_status();

		$("#btn_get_msapin_loading").hide();

		$('#myTabs a').click(function (e) {
			e.preventDefault();
			$(this).tab('show');
		});

		/*power*/
		$("#btn_get_cfpv").click(function(){
			// var cfpv_get_p1 = $("#cfpv_get_p1").val();
			// console.log("btn_get_cfpv...");
			// url = "cgi/cgi_host.php?opt=btn_get_cfpv"+ "&cfpv_get_p1=" + cfpv_get_p1;
			// $.get(url, function(data, status){
			// 	console.log(data);
			// 	ret = data.split(',')
			// 	$("#cfpv" + ret[0]).html(ret[1]);
			// });

			console.log("btn_get_cfpv...");
			cfpv_get_p1='-gvcc';
			url = "cgi/cgi_host.php?opt=btn_get_cfpv"+ "&cfpv_get_p1=" + cfpv_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				ret = data.split(',')
				$("#cfpv" + ret[0]).html(ret[1]);
			});

			cfpv_get_p1='-ghost';
			url = "cgi/cgi_host.php?opt=btn_get_cfpv"+ "&cfpv_get_p1=" + cfpv_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				ret = data.split(',')
				$("#cfpv" + ret[0]).html(ret[1]);
			});

			cfpv_get_p1='-gmdio';
			url = "cgi/cgi_host.php?opt=btn_get_cfpv"+ "&cfpv_get_p1=" + cfpv_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				ret = data.split(',')
				$("#cfpv" + ret[0]).html(ret[1]);
			});

			cfpv_get_p1='-g5v5';
			url = "cgi/cgi_host.php?opt=btn_get_cfpv"+ "&cfpv_get_p1=" + cfpv_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				ret = data.split(',')
				$("#cfpv" + ret[0]).html(ret[1]);
			});

		});

		$("#btn_set_cfpv").click(function(){
			var cfpv_set_p1 =  $("#cfpv_set_p1").val();
			console.log("btn_set_cfpv...");
			url = "cgi/cgi_host.php?opt=btn_set_cfpv" + "&cfpv_set_p1=" + cfpv_set_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_cfpi").click(function(){
			var cfpi_get_p1 = $("#cfpi_get_p1").val();

			console.log("btn_get_cfpi...");
			url = "cgi/cgi_host.php?opt=btn_get_cfpi"+ "&cfpi_get_p1=" + cfpi_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				$("#cfpi_txt").html(data);

			});
		});

		$("#btn_get_cfpwr").click(function(){
			var cfpwr_get_p1 = $("#cfpwr_get_p1").val();

			console.log("btn_get_cfpwr...");
			url = "cgi/cgi_host.php?opt=btn_get_cfpwr"+ "&cfpwr_get_p1=" + cfpwr_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				$("#cfpwr_txt").html(data);

			});
		});

		
		$("#btn_get_cfpip").click(function(){
			console.log("btn_get_cfpip...");
			url = "cgi/cgi_host.php?opt=btn_get_cfpip";
			$.get(url, function(data, status){
				console.log(data);
				$("#cfpip_txt").html(data);

			});
		});

		$("#btn_set_cfpip").click(function(){
			var cfpip_set_p1 =  $("#cfpip_set_p1").val();
			console.log("btn_set_cfpip...");
			url = "cgi/cgi_host.php?opt=btn_set_cfpip" + "&cfpip_set_p1=" + cfpip_set_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_cfpwroff").click(function(){
			console.log("btn_get_cfpwroff...");
			url = "cgi/cgi_host.php?opt=btn_get_cfpwroff";
			$.get(url, function(data, status){
				console.log(data);
				$("#cfpwroff_txt").html(data);

			});
		});

		$("#btn_set_cfpwroff").click(function(){
			var cfpwroff_set_p1 =  $("#cfpwroff_set_p1").val();
			console.log("btn_set_cfpwroff...");
			url = "cgi/cgi_host.php?opt=btn_set_cfpwroff" + "&cfpwroff_set_p1=" + cfpwroff_set_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});
		

		/*mdio*/
		$("#btn_get_mdd").click(function(){
			console.log("btn_get_mdd...");
			url = "cgi/cgi_host.php?opt=btn_get_mdd";
			$.get(url, function(data, status){
				console.log(data);
				$("#mdd_txt").html(data);

			});
		});

		$("#btn_set_mdd").click(function(){
			var mdd_p1 =  $("#mdd_p1").val();
			console.log("btn_set_mdd...");
			url = "cgi/cgi_host.php?opt=btn_set_mdd" + "&mdd_p1=" + mdd_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_mdda").click(function(){
			var mdda_p1 =  $("#mdda_p1").val();
			console.log("btn_get_mdda...");
			url = "cgi/cgi_host.php?opt=btn_get_mdda" + "&mdda_p1=" + mdda_p1;
			$.get(url, function(data, status){
				console.log(data);
				$("#mdda_txt").html(data);

			});
		});

		$("#btn_set_mdda").click(function(){
			var mdda_p1 =  $("#mdda_p1").val();
			console.log("btn_set_mdda...");
			url = "cgi/cgi_host.php?opt=btn_set_mdda" + "&mdda_p1=" + mdda_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});


		$("#btn_get_mdio").click(function(){
			var mdio_p1 =  $("#mdio_p1").val();
			console.log("btn_get_mdio...");
			url = "cgi/cgi_host.php?opt=btn_get_mdio" + "&mdio_p1=" + mdio_p1;
			$.get(url, function(data, status){
				console.log(data);
				$("#mdio_txt").html(data);

			});
		});

		$("#btn_set_mdio").click(function(){
			var mdio_p1 =  $("#mdio_p1").val();
			var mdio_p2 =  $("#mdio_p2").val();
			console.log("btn_set_mdio...");
			url = "cgi/cgi_host.php?opt=btn_set_mdio" + "&mdio_p1=" + mdio_p1 + "&mdio_p2=" + mdio_p2;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_set_mda").click(function(){
			var mda_p1 =  $("#mda_p1").val();
			console.log("btn_set_mda...");
			url = "cgi/cgi_host.php?opt=btn_set_mda" + "&mda_p1=" + mda_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_mds").click(function(){
			console.log("btn_get_mds...");
			url = "cgi/cgi_host.php?opt=btn_get_mds";
			$.get(url, function(data, status){
				console.log(data);
				$("#mds_txt").html(data);

			});
		});

		$("#btn_set_mds").click(function(){
			var mds_p1 =  $("#mds_p1").val();
			console.log("btn_set_mds...");
			url = "cgi/cgi_host.php?opt=btn_set_mds" + "&mds_p1=" + mds_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});


		/*msa pin*/
		function get_msapin()
		{
			url = "cgi/cgi_host.php?opt=get_msapin"
			$.get(url, function(data, status){
				d = JSON.parse(data);
				console.log(d);
				
				$.each(d,function(index,value){
					console.log(index);
					$("#pin_" + index).html(value);


					if(value == 1)
						$("#cb_pin_" + index).attr("checked", true);
					else
						$("#cb_pin_" + index).attr("checked", false);
				});
				$("#btn_get_msapin_loading").hide();
			});
		}


		$("#btn_get_msapin").click(function () {
			$("#btn_get_msapin_loading").show();
			curr_state_txt_get();
			get_msapin();
		});


		/*other*/
		$("#btn_get_pcbatemp").click(function(){
			var pcbatemp_get_p1 = $("#pcbatemp_get_p1").val();

			console.log("btn_get_pcbatemp...");
			url = "cgi/cgi_host.php?opt=btn_get_pcbatemp"+ "&pcbatemp_get_p1=" + pcbatemp_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				//$("#pcbatemp_txt").html(data);
				ret = data.split(',')
				$("#pcbatemp" + ret[0]).html(ret[1]);
			});
		});

		$("#btn_get_jlink").click(function(){
			console.log("btn_get_jlink...");
			url = "cgi/cgi_host.php?opt=btn_get_jlink";
			$.get(url, function(data, status){
				console.log(data);
				$("#jlink_txt").html(data);

			});
		});

		$("#btn_set_jlink").click(function(){
			var jlink_set_p1 =  $("#jlink_set_p1").val();
			console.log("btn_set_jlink...");
			url = "cgi/cgi_host.php?opt=btn_set_jlink" + "&jlink_set_p1=" + jlink_set_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_bmset").click(function(){
			var bmset_get_p1 =  $("#bmset_get_p1").val();
			console.log("btn_get_bmset...");
			url = "cgi/cgi_host.php?opt=btn_get_bmset"+ "&bmset_get_p1=" + bmset_get_p1;
			$.get(url, function(data, status){
				console.log(data);
				//$("#bmset_txt").html(data);
				ret = data.split(',')
				$("#bmset" + ret[0]).html(ret[1]);

			});
		});

		$("#btn_set_bmset").click(function(){
			var bmset_set_p1 =  $("#bmset_set_p1").val();
			var bmset_set_p2 =  $("#bmset_set_p2").val();
			console.log("btn_set_bmset...");
			url = "cgi/cgi_host.php?opt=btn_set_bmset" + "&bmset_set_p1=" + bmset_set_p1 + "&bmset_set_p2=" + bmset_set_p2;
			$.get(url, function(data, status){
				console.log(data);
			});
		});



		$("#btn_get_fan_rate").click(function(){

			console.log("btn_get_fan_rate...");
			url = "cgi/cgi_host.php?opt=btn_get_fan_rate";
			$.get(url, function(data, status){
				console.log(data);
				$("#fan_rate_txt").html(data);

			});
		});


		$("#btn_set_fan_rate").click(function(){
			var fan_rate_p1 =  $("#fan_rate_p1").val();
			console.log("btn_set_fan_rate...");
			url = "cgi/cgi_host.php?opt=btn_set_fan_rate" + "&fan_rate_p1=" + fan_rate_p1;
			$.get(url, function(data, status){
				console.log(data);
			});
		});


		$("#write_password").click(function(){
			console.log("write_password...");
			url = "cgi/cgi_host.php?opt=write_password";
			$.get(url, function(data, status){
				// console.log(data);
				toastr["success"]("write password ok!");
			});
		});


	});
	</script>

</body>
</html>