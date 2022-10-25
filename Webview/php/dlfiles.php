<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Download</title>



</head>
<body>

	<?php include 'menu.php' ?>

	<div class="row">
	  <div class="col-md-6">
	  <h2>Download</h2>
	  <form>
			<table class="table table-hover">

				<tr>
					<td>Type</td>

					<td>
					<select id="file_type" style="width:430px; height:36px" onchange="show_hide_item()">
					<option value="dwld_mfw" selected>Module Firmware (Provide Merged File!)</option>
					<!--<option value="mcu">mcu</option>-->
					<!--<option value="fpga">fpga</option-->
					<!-- <option value="dsp">dsp</option> -->
				<!-- 	<option value="old_config_table" class="<//?= $Debug?>">old config table</option> -->
					<option value="config_table" class="<?= $Debug?>">Config Table</option>
					<option value="nvr" class="<?= $Debug?>">NVR</option>
					<!-- <option value="dwld">download DSP image to host flash</option> -->

					<!-- <option value="dsp_firmware" class="<//?= $Debug?>">dsp firmware</option> -->

					<option value="dsp_firmware_a" class="<?= $Debug?>">DSP Firmware Image A</option>
					<option value="dsp_firmware_b" class="<?= $Debug?>">DSP Firmware Image B</option>

					<option value="itla_firmware" class="<?= $Debug?>">ITLA Firmware</option>
					</select>

					&nbsp;&nbsp;&nbsp;&nbsp;
					<span id="write_mode_span" class="hide">
					Write Mode
					<select id="write_mode" style="width:100px; height:30px">
						<option value="slow">Normal</option>
						<option value="quick" selected>Quick</option>
					</select>
					</span>

					<span id="dwld_start_address_span" class="hide">
						Start Address
						<input type="text" id="dwld_start_address" value="0x10000" style="width:100px; height:30px">
					</span>

					</td>
				</tr>

				<tr>
				<td colspan="2">

					<input type="file" id="dlfile" name="dlfile">

					<span style="color: red">Hint: Do not include spaces in the file name.</span>
				</td>
				</tr>

				<tr>
				<td colspan="2">
					<button type="submit" id="btn_upload" class="btn btn-success">Submit</button>
				</td>
				</tr>

				<tr>
				<td colspan="2">
					<span id="upload"><img src="assets/imgs/upload.gif" width="48"></span>
					<span id="fileinfo"></span>
				</td>
				</tr>
			</table>
		</form>

		<hr>
		<br>
        <table class="table table-condensed" id="cmd_btn_block">
            <tr>
                <td>
<!--                     <button class="btn btn-success" id="only_move_data">
                        Only Move Data to Module
                        &nbsp;&nbsp;
                        <i id="only_move_data_loading" class="fa fa-refresh fa-spin fa-fw"></i>
                    </button>
 -->
                    &nbsp;&nbsp;&nbsp;&nbsp;
<!--                     <button class="btn btn-primary" id="verify_data">Verify Data
                        &nbsp;&nbsp;
                        <i id="verify_data_loading" class="fa fa-refresh fa-spin fa-fw"></i>
                    </button> -->

                </td>
            </tr>

            <tr>
                <td>
<!--                     <button class="btn btn-primary" id="clear_config" title="Clear new config talbe">
                    	Clear Config
                    </button>
                    &nbsp;&nbsp;&nbsp;&nbsp; -->
                    <button class="btn btn-primary" id="btn_activate" title="activate another image">
                    	Activate
                    </button>
<!--                     &nbsp;&nbsp;&nbsp;&nbsp;
                    <button class="btn btn-primary" id="btn_activatex" title="force activate another image">
                    	ActivateX
                    </button> -->
                    &nbsp;&nbsp;&nbsp;&nbsp;
                    <button class="btn btn-primary" id="btn_copy" title="copy image from active to inactive">
                    	Copy
                    </button>


                    &nbsp;&nbsp;&nbsp;&nbsp;
                    <button class="btn btn-primary <?= $Debug?>" id="btn_export_module_config_file" title="export module config fiel to local">
                    	Export Module Config  <i class="glyphicon glyphicon-download-alt"></i>
                    </button>

                    &nbsp;&nbsp;&nbsp;&nbsp;
                    <button class="btn btn-primary <?= $Debug?>" id="btn_export_nvr_file">
                    	Export NVR File  <i class="glyphicon glyphicon-download-alt"></i>
                    </button>                    
                </td>
            </tr>

            <tr>
                <td style="background-color: #FFFFCC">
                    <span id="cmd_btn_block_info">---</span>
                </td>
            </tr>
        </table>
        <div class="alert alert-danger" role="alert">
            <b>Warning!</b><br><br>
            Do NOT click other pages or other operations in any step of data processing, moving, verifying, otherwise the current operation may be terminated.
        </div>
	  </div>


  	  <div class="col-md-6">
  	  	 <h2 class="<?= $Debug?>">Version</h2>

		 <table class="table table-hover <?= $Debug?>">
			<tr>
				<td width="25%">Firmware</td>
				<td>Release</td>
				<td>Active</td>
				<td>Encrypt</td>
			</tr>

			<tr>
				<td>MCU Main A</td>
				<td id="mcu_main_a_version">---</td>
				<td id="mcu_main_a_active">---</td>
				<td>-</td>
			</tr>

			<tr>
				<td>MCU Main B</td>
				<td id="mcu_main_b_version">---</td>
				<td id="mcu_main_b_active">---</td>
				<td>-</td>
			</tr>


			<tr>
				<td>MCU Slave A</td>
				<td id="mcu_slave_a_version">---</td>
				<td id="mcu_slave_a_active">---</td>
				<td>-</td>
			</tr>

			<tr>
				<td>MCU Slave B</td>
				<td id="mcu_slave_b_version">---</td>
				<td id="mcu_slave_b_active">---</td>
				<td>-</td>
			</tr>


			<tr>
				<td>DSP A</td>
				<td id="dsp_a_version">---</td>
				<td id="dsp_a_active">---</td>
				<td id="dsp_a_encrypt">---</td>
			</tr>

			<tr>
				<td>DSP B</td>
				<td id="dsp_b_version">---</td>
				<td id="dsp_b_active">---</td>
				<td id="dsp_b_encrypt">---</td>
			</tr>

			<tr>
				<td>Hardware</td>
				<td id="hw_version">---</td>
				<td >-</td>
				<td id="hw_encrypt">---</td>
			</tr>


			<tr>
				<td colspan=4>
				<button class="btn btn-success" id="btn_get_mod_dsp_info2">
				Get
				</button>	
				</td>
	
			</tr>	
		</table>



  	  </div>
	</div>

	

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
	function show_hide_item()
	{
		var dl_type = $("#file_type").val();

		if(dl_type == 'dwld')
		{
			$('#dwld_start_address_span').show();
			$('#write_mode_span').hide();
		}
		else
		{
			$('#dwld_start_address_span').hide();
			$('#write_mode_span').show();
		}

	}

	$(document).ready(function(){
		show_hide_item();
		$("#upload").hide();
		$("#only_move_data_loading").hide();
		$("#verify_data_loading").hide();


		
	    $('#btn_get_mod_dsp_info2').click(function() {

	        url = "cgi/cgi_settings.php?opt=btn_get_mod_dsp_info2";
	        $.get(url, function(data, status) {
	     		// console.log(data);
	   //   		d=data.split(',')
	   //   		console.log(d);

				// $("#a_dsp_version").html(d[0]);
				// $("#b_dsp_version").html(d[1]);
				// $("#a_dsp_status").html(d[2]);
				// $("#b_dsp_status").html(d[3]);

				// $("#a_mf_version").html(d[4]);
				// $("#b_mf_version").html(d[5]);
				// $("#a_mf_status").html(d[6]);
				// $("#b_mf_status").html(d[7]);

	        console.log(data);
	        d = JSON.parse(data);

	        // $("#twi_rate").val(d["twi_rate"]).prop("selected", true);
	        // $("#twi_if").html(d["twi_if"] == 0 ? "FPGA" : "MCU");
			$("#mcu_main_a_version").html(d["FW_image_A_main"]["release"]);
			$("#mcu_main_a_active").html(d["FW_image_A_main"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#mcu_main_b_version").html(d["FW_image_B_main"]["release"]);
			$("#mcu_main_b_active").html(d["FW_image_B_main"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#mcu_slave_a_version").html(d["FW_image_A_slave"]["release"]);
			$("#mcu_slave_a_active").html(d["FW_image_A_slave"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#mcu_slave_b_version").html(d["FW_image_B_slave"]["release"]);
			$("#mcu_slave_b_active").html(d["FW_image_B_slave"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#dsp_a_version").html(d["DSP_image_A"]["release"]);
			$("#dsp_a_active").html(d["DSP_image_A"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');
			$("#dsp_a_encrypt").html(d["DSP_image_A"]["encrypt"] == 'true' ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#dsp_b_version").html(d["DSP_image_B"]["release"]);
			$("#dsp_b_active").html(d["DSP_image_B"]["active"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

			$("#dsp_b_encrypt").html(d["DSP_image_B"]["encrypt"]  ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');


			$("#hw_version").html(d["HW_info"]["HW_VER_ID"]);
			$("#hw_encrypt").html(d["HW_info"]["DSP_ENCRYPT_TYPE"] == 1 ? '<span style="color:green"><i class="glyphicon glyphicon-ok"></i></span>':'<span style="color:red"><i class="glyphicon glyphicon-remove"></i></span>');

	        });
	    })






	    $('#only_move_data').click(function() {
	        $("#only_move_data_loading").show();
	        $("#cmd_btn_block_info").html("Moving data will take a few minutes. please wait... ");

	        url = "cgi/cgi_dlfiles.php?opt=only_move_data";
	        $.get(url, function(data, status) {
	            $("#only_move_data_loading").hide();
	            console.log(data);
	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Move data OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Move data error!</font>");
	        });
	    })


	    $('#verify_data').click(function() {
	        $("#verify_data_loading").show();
	        $("#cmd_btn_block_info").html("Verifying Data... ");

	        url = "cgi/cgi_dlfiles.php?opt=verify_data";
	        $.get(url, function(data, status) {
	            $("#verify_data_loading").hide();
	            console.log(data);
	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Verify Data OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Verify Data Error!</font>");
	        });
	    })


	    $('#clear_config').click(function() {
	        // $("#verify_data_loading").show();
	        // $("#cmd_btn_block_info").html("Verifying Data... ");

	        url = "cgi/cgi_dlfiles.php?opt=clear_config";
	        $.get(url, function(data, status) {
	            // $("#verify_data_loading").hide();
	            console.log(data);

	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Clear OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Clear Error!</font>");
	        });
	    })


	   	$('#btn_activate').click(function() {
	        url = "cgi/cgi_dlfiles.php?opt=btn_activate";
	        $.get(url, function(data, status) {
	            // $("#verify_data_loading").hide();
	            console.log(data);

	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Activate another image. OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Activate another image. Error!</font>");
	        });
	    })

	   	$('#btn_activatex').click(function() {
	        url = "cgi/cgi_dlfiles.php?opt=btn_activatex";
	        $.get(url, function(data, status) {
	            // $("#verify_data_loading").hide();
	            console.log(data);

	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Force activate another image. OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Force activate another image. Error!</font>");
	        });
	    })

	   	$('#btn_copy').click(function() {
	        url = "cgi/cgi_dlfiles.php?opt=btn_copy";
	        $.get(url, function(data, status) {
	            // $("#verify_data_loading").hide();
	            console.log(data);

	            if (data == "ok")
	                $("#cmd_btn_block_info").html("<font color=green>Copy image from active to inactive. OK.</font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Copy image from active to inactive. Error!</font>");
	        });
	    })


	   	$('#btn_export_module_config_file').click(function() {
	   		$("#cmd_btn_block_info").html("<font color=blue>Exporting ... </font>");

	        url = "cgi/cgi_dlfiles.php?opt=btn_module_sn";
	        $.get(url, function(mod_sn, status) {
	            console.log(mod_sn);

	            if (mod_sn != "error")
	 			{
			        url = "cgi/cgi_dlfiles.php?opt=btn_export_module_config_file&mod_sn="+mod_sn;
			        $.get(url, function(data, status) {
			            // $("#verify_data_loading").hide();
			            console.log(data);
			            if (data == "ok")
			                $("#cmd_btn_block_info").html("<font color=green><b>Successfully exported ! The file is saved in :</b><br> \\CFP2-DCO-chameleon\\Release\\CFG\\ACFP2-module-config-[SN]-[TIMESTAMP].xlsx </font>");
			            else
			                $("#cmd_btn_block_info").html("<font color=red>Error!</font>");
			        });
	 			}
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Error!</font>");
	        });

	    })
	    
	   	$('#btn_export_nvr_file').click(function() {
	   		$("#cmd_btn_block_info").html("<font color=blue>Exporting ... </font>");

	        url = "cgi/cgi_dlfiles.php?opt=btn_export_nvr_file";

	        $.get(url, function(data, status) {
	            // $("#verify_data_loading").hide();
	            console.log(data);

	            if (data != "error")
	                $("#cmd_btn_block_info").html("<font color=green><b>Successfully exported ! The file is saved in :</b><br> "+ data + " </font>");
	            else
	                $("#cmd_btn_block_info").html("<font color=red>Error!</font>");
	        });
	    })	    


		//form Submit
		$("form").submit(function(evt){	
				if($("#dlfile").val() == "")
				{
					//alert("Please select a file first!");
					$("#fileinfo").html("<font color=red>Please select a file first !</font>");
					return false;
				}

				$("#upload").show();
				$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait, downloading ...</font>");
				//evt.preventDefault();
				var file_type = $("#file_type").val();
				var write_mode = $("#write_mode").val();
				var dwld_start_address = $("#dwld_start_address").val();


				var formData = new FormData($(this)[0]);
				$.ajax({
					url: 'cgi/cgi_dlfiles.php?opt=set_dlfiles' + "&file_type=" + file_type+ "&write_mode=" + write_mode + "&dwld_start_address=" + dwld_start_address,
					type: 'POST',
					data: formData,
					async: true,
					cache: false,
					contentType: false,
					enctype: 'multipart/form-data',
					processData: false,
					success: function (response) {
						//fileinfo = response.split(",")
						// alert(fileinfo[0] + ": " + fileinfo[1]);
						$("#upload").hide();
						//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
						$("#fileinfo").html(response);
					}
				});
				return false;
			});
		
		
	
	
	
	});

	</script>
</body>
</html>