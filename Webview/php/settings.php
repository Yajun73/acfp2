<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/toastr.min.css" rel="stylesheet">
	<title>Webview - Settings</title>
</head>

<body>

	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar1">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text1"> connect info </span>
	</div>

	<div class="row">
	  <div class="col-md-5">

		<h2>
		Settings <a href="settings.php"><i style="font-size:19px" class='glyphicon glyphicon-refresh'></i></a>
		</h2>

		<div class="alert alert-success alert-dismissible" role="alert" id="info_bar">
			<button type="button" class="close" data-dismiss="alert" aria-label="Close">
			<span aria-hidden="true">&times;</span>
			</button>
			<span id="info_bar_text"> </span>
		</div>

	  	<h3>Device</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>Port</td>
					<td>
						<select id="port_val" style="width:140px; height:30px">
						</select>
					</td>
				</tr>
				<tr class="hide">
					<td>Baudrate</td>
					<td><input type="text" style="width:140px; height:30px" id="baudrate_val"></td>
				</tr>
				<tr>
					<td colspan="2">
						<button class="btn btn-primary" id="btn_set_device_settings">
						Set
						</button>
					</td>
				</tr>
			</table>

		<!--
	  	<h3>GUI Upgrade</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>
						<button class="btn btn-success" id="btn_software_upgrade">
						Upgrade
						</button>
						&nbsp;&nbsp;
						<span id="upgrade_txt">
							 <i class="fa fa-spinner fa-spin"></i>
							 &nbsp;<span style='color:blue;font-size:14px'>Checking...</span>
						</span>
					</td>
				</tr>
			</table>
		-->

 	  	<h3>Information</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td  width="35%">
					FW
					</td>
					<td>
					<span id="fw_txt" style="color:#666;font-size: 12px">---</span>
					</td>
				</tr>
				<tr>
					<td>
					GUI
					</td>
					<td>
					<span id="gui_txt" style="color:#666;font-size: 12px">---</span>
					</td>
				</tr>

				<tr>
					<td  width="35%">
					EVB Version
					</td>
					<td>
					<span id="evb_txt" style="color:#666;font-size: 12px">---</span>
					</td>
				</tr>

			</table>

<!--
		<span class="<--?= $Debug?>">
        <h4>Module Information</h4>
        <table class="table table-hover table-condensed">
            <tr>
                <td style="font-size: 12px" width="35%">
                    Module MCU Version
                    <br>
                    <button class="btn btn-primary" id="btn_get_mod_info">Get</button>
                </td>
                <td>
                    <span id="mod_info_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>
     
                 <tr>
                <td style="font-size: 12px" width="35%">
                    Module DSP Version
                    <br>
                    <button class="btn btn-primary" id="btn_get_mod_dsp_info">Get</button>
                </td>
                <td>
                    <span id="mod_dsp_info_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>
        </table>
    	</span> -->


    	<!-- 	Vendor name, module name and S/<NAV> -->
        <table class="table table-hover table-condensed <?= $Debug?>">
            <tr>
                <td width="35%">
                    Vendor Name
                </td>
                <td>
                    <span id="vendor_name_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>
     
            <tr>
                <td  width="35%">
                    Module Name
                </td>
                <td>
                    <span id="module_name_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>

     
            <tr>
                <td  width="35%">
                    S/N
                </td>
                <td>
                    <span id="module_sn_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>

            <tr>
                <td  width="35%">
                   DSP Working Mode
                </td>
                <td>
                    <span id="dsp_working_mode_txt" style="color:#666;font-size: 12px">---</span>
                </td>
            </tr>
       
             <tr>
                <td colspan="3">
                     <button class="btn btn-success" id="btn_get_mod_info1">Get</button>
                </td>
            </tr>
  
        </table>


		<h3 class="<?= $Debug?>">DSP Working Mode</h3>
		 <table class="table table-hover table-condensed <?= $Debug?>">
			<tr>
				<td width="35%">Mode select</select></td>
				<td>
					<select id="dsp_working_mode" style="width:140px; height:30px">
						<option value="---">---</option>
						<!-- <option value="1">16QAM-PS</option> -->
						<option value="1">200G-QPSK</option>
						<option value="2">400ZR</option>
					</select>
				</td>
			</tr>

			<tr>
				<td colspan="3">
					<button class="btn btn-primary" id="btn_set_dsp_working_mode">
					Switch
					</button>
				</td>
			</tr>


			<tr>
				<td class="alert alert-info" role="alert" colspan="3">
       
                    <b>Hint!</b><br>
                    please wait ...<br>
                    If the working mode is changed, the module is ready for a while.
				</td>
			</tr>
		</table>

	  </div>


	  <div class="col-md-7" >
	
	  		<h3 class="<?= $Debug?>">Module Information</h3>
			<br>
			<h4 class="<?= $Debug?>">DSP Info</h4>
			 <table class="table table-hover table-condensed <?= $Debug?>">
				<tr>
					<td width="10%">DSP Image</td>
					<td>Length</td>
					<td>CRC</td>
					<td>Version</td>
					<td>Operate</td>
				</tr>

				<tr>
					<td>A</td>
					<td id="a_dsp_info_len">---</td>
					<td id="a_dsp_info_crc">---</td>
					<td id="a_dsp_info_ver">---</td>
					<td>
						<button class="btn btn-danger" onclick="erase('A')">Erase A</button>
					</td>
				</tr>

				<tr>
					<td>B</td>
					<td id="b_dsp_info_len">---</td>
					<td id="b_dsp_info_crc">---</td>
					<td id="b_dsp_info_ver">---</td>
					<td>
						<button class="btn btn-danger" onclick="erase('B')">Erase B</button>
					</td>
				</tr>	

				<tr>
					<td>
						<button class="btn btn-success" id="btn_get_mod_dsp_info1">
							Get DSP Info
							&nbsp;&nbsp;
							<i id="btn_get_mod_dsp_info1_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
					<td></td>
					<td></td>
					<td></td>
					<td>
					</td>
				</tr>			
			</table>


			<h4 class="<?= $Debug?>">MCU Info</h4>
			 <table class="table table-hover table-condensed <?= $Debug?>">
				<tr>
					<td width="10%">Image</td>
					<td>Version</td>
					<td>Status</td>
				</tr>

				<tr>
					<td>A</td>
					<td id="a_mf_version">---</td>
					<td id="a_mf_status">---</td>
				</tr>

				<tr>
					<td>B</td>
					<td id="b_mf_version">---</td>
					<td id="b_mf_status">---</td>
				</tr>	

				<tr>
					<td>
						<button class="btn btn-success" id="btn_get_mf_version">
							Get MCU Info
							&nbsp;&nbsp;
							<i id="btn_get_mf_version_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
					<td></td>
					<td></td>
				</tr>			
			</table>
			<br>

	  	<!-- <h3>GUI</h3> -->
			<!-- <table class="table table-hover table-condensed">
				<tr>
					<td width="35%">Current</td>
					<td>
						<select id="prod_name" style="width:140px; height:30px">
							<option value="CFP2-DCO">CFP2-DCO</option>
							<option value="CFP-DCO">CFP-DCO</option>
						</select>

						<button class="btn btn-primary" id="btn_set_prod_switch">
						Switch
						</button>
					</td>
				</tr>
			</table> -->

			<!-- <table class="table table-hover table-condensed">
				<tr>
					<td width="35%">DSP Pop-Win</td>
					<td>
						<select id="dsp_pop_win" style="width:140px; height:30px">
						<option value="enable">enable</option>
						<option value="disable">disable</option>
						</select>
					
						<button class="btn btn-primary" id="btn_set_dsp_pop_win">
							Set
						</button>
					</td>
				</tr>

			</table> -->
	  </div>
	  <div class="col-md-5">
	  </div>

	</div>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/toastr.min.js"></script>	
	<script type="text/javascript">

		function check_connect_status()
		{
			$("#info_bar1").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text1").html("Please check COM port connectivity ...");
					$("#info_bar1").show();
				}

			});
		}

		function erase(img) {
			yes_or_no = confirm("Erase DSP imgage " + img + ". Sure?" );
			if(yes_or_no)
			{
				url = "cgi/cgi_settings.php?opt=dsp_erase" + "&img=" + img;
				$.get(url, function(data, status){
					console.log(data);
					// alert(data);
					toastr["success"](data);
				});

			}
		}


		function btn_get_device_settings()
		{
			url = "cgi/cgi_settings.php?opt=get_settings_1";
			$.get(url, function(data, status){
				console.log(data)
				d = JSON.parse(data)
				console.log(d)
				$("#baudrate_val").val(d.baudrate);
				$("#port_val").html(d.port);
			});
		}

		function btn_get_fw_version()
		{
			url = "cgi/cgi_settings.php?opt=btn_get_fw_version";
			$.get(url, function(data, status){
				console.log(data);
				$("#fw_txt").html(data);
			});
		}

		function btn_get_gui_version()
		{
			url = "cgi/cgi_settings.php?opt=btn_get_gui_version";
			$.get(url, function(data, status){
				console.log(data);
				$("#gui_txt").html('VER'+data);
			});
		}


		function btn_get_evb_version()
		{
			url = "cgi/cgi_settings.php?opt=btn_get_evb_version";
			$.get(url, function(data, status){
				console.log(data);
				if( data == "47324732")
				{
					$("#evb_txt").html("G2");
				}
				else
				{
					$("#evb_txt").html("G1");
				}
			});
		}


		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();
			$("#upgrade_txt").hide();
			$("#btn_get_mod_dsp_info1_loading").hide();
			$("#btn_get_mf_version_loading").hide();
			
			btn_get_gui_version();
			btn_get_device_settings();
			btn_get_fw_version();
			btn_get_evb_version();
			
			var p = localStorage.getItem('prod_name');
			if(p)
				$('#prod_name').val( p ).prop('selected',true);
			else
				$('#prod_name').val( 'CFP2-DCO' ).prop('selected',true);

			var  d = localStorage.getItem('dsp_pop_win');
			if(d)
				$('#dsp_pop_win').val( d ).prop('selected',true);
			else
				$('#dsp_pop_win').val( 'enable' ).prop('selected',true);


			$("#btn_get_mod_info").click(function(){
				url = "cgi/cgi_settings.php?opt=btn_get_mod_info";
				$.get(url, function(data, status){
					console.log(data)
					$("#mod_info_txt").html(data);
				});
			});

			$("#btn_get_mod_info1").click(function(){
				url = "cgi/cgi_settings.php?opt=btn_get_mod_info1";
				$.get(url, function(data, status){
					console.log(data);
					d = data.split(',');
					$("#vendor_name_txt").html(d[0]);
					$("#module_name_txt").html(d[1]);
					$("#module_sn_txt").html(d[2]);
					$("#dsp_working_mode_txt").html(d[3]);
				});
			});



			$("#btn_set_dsp_working_mode").click(function(){
				dsp_working_mode 	= $("#dsp_working_mode").val();
				if(dsp_working_mode=="---")
				{
					// alert("Invalid value.");
					return false;
				}
				url = "cgi/cgi_settings.php?opt=set_dsp_working_mode" + "&dsp_working_mode=" + dsp_working_mode;
				$.get(url, function(data, status){
					console.log(data)
					// $("#info_bar_text").html(data);
					// $("#info_bar").show();
					alert('The DSP operating mode has been switched and it may take a while to stabilize.');
				});
			});


			$("#btn_get_mod_dsp_info").click(function(){
				url = "cgi/cgi_settings.php?opt=btn_get_mod_dsp_info";
				$.get(url, function(data, status){
					console.log(data)
					$("#mod_dsp_info_txt").html(data);
				});
			});

			$("#btn_get_mod_dsp_info1").click(function(){
				$("#btn_get_mod_dsp_info1_loading").show();
				url = "cgi/cgi_settings.php?opt=btn_get_mod_dsp_info1";
				$.get(url, function(data, status){
					console.log(data);
					d=data.split(',');
					$("#a_dsp_info_len").html(d[0]);
					$("#a_dsp_info_crc").html(d[1]);
					$("#a_dsp_info_ver").html(d[2]);

					$("#b_dsp_info_len").html(d[3]);
					$("#b_dsp_info_crc").html(d[4]);
					$("#b_dsp_info_ver").html(d[5]);
					$("#btn_get_mod_dsp_info1_loading").hide();
				});
			});

			$("#btn_get_mf_version").click(function(){
				$("#btn_get_mf_version_loading").show();
				url = "cgi/cgi_settings.php?opt=btn_get_mf_version";
				$.get(url, function(data, status){
					console.log(data);
					d=data.split(',');
					$("#a_mf_version").html(d[0]);
					$("#a_mf_status").html(d[1]);
					$("#b_mf_version").html(d[2]);
					$("#b_mf_status").html(d[3]);
					$("#btn_get_mf_version_loading").hide();
				});
			});

			$("#btn_set_device_settings").click(function(){
				device_port_val 	= $("#port_val").val();
				device_baudrate_val = $("#baudrate_val").val();

				if(device_port_val=="" || device_baudrate_val=="")
				{
					alert("Invalid value.");
					return false;
				}

				url = "cgi/cgi_settings.php?opt=set_settings_1" + "&device_port_val=" + device_port_val + "&device_baudrate_val=" + device_baudrate_val;
				$.get(url, function(data, status){
					console.log(data)
					$("#info_bar_text").html(data);
					$("#info_bar").show();
				});
			});

			$("#btn_software_upgrade").click(function(){
				$("#upgrade_txt").show();

				url = "cgi/cgi_settings.php?opt=set_software_upgrade";

				$.get(url, function(data, status){
					console.log(data)
					if(data == 'upgrade ok')
						$("#upgrade_txt").html("<span style='color:blue;font-size:14px'>Upgrade OK.</span>");
					else 
						$("#upgrade_txt").html("<span style='color:blue;font-size:14px'>No update available.</span>");
				});

			});

			
			$("#btn_set_prod_switch").click(function(){
				//alert("save to local");
				prod_name = $("#prod_name").val();
				localStorage.setItem('prod_name', prod_name);
				location.reload();
			});

			$("#btn_set_dsp_pop_win").click(function(){
				dsp_pop_win = $("#dsp_pop_win").val();
				localStorage.setItem('dsp_pop_win', dsp_pop_win);
				//location.reload();
			});
			

		});
	</script>

</body>
</html>