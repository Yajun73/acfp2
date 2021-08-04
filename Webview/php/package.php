<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - Package</title>
</head>
<body>

	<?php include 'menu.php' ?>

	<form>
	<div class="row">
	  <div class="col-md-6">
	  	<!-- <h3>Package</h3> -->
	  	<div class="panel panel-primary">
		  <!-- Default panel contents -->
		  <div class="panel-heading">Package Options</div>
			<table class="table table-condensed">
			<tr class="hide">
			<td width="30%">Product Type</td>
			<td>
				<select id="prod_type" style="width:220px; height:30px">
					<option value="CFP2-DCO-Chameleon">CFP2-DCO-Chameleon</option>
				</select>
			</td>
			</tr>

			<!-- 			
			<tr>
			<td>Product Version</td>
			<td>
				<select id="prod_version" style="width:140px; height:30px">
					<option value="02">02</option>
				</select>
			</td>
			</tr> 
			-->

			<tr>
			<td>Select pack file(s)...</td>
			<td>
			Module Firmware
			<input  name = "cb_mfw" onclick="cb_evt('mfw')" class="my_checkbox" id="cb_mfw" type="checkbox">
			&nbsp;&nbsp;

			DSP
			<input  name = "cb_dsp" onclick="cb_evt('dsp')" class="my_checkbox" id="cb_dsp" type="checkbox">
			&nbsp;&nbsp;

			Config
			<input  name = "cb_config" onclick="cb_evt('config')" class="my_checkbox" id="cb_config" type="checkbox">
			&nbsp;&nbsp;			
			</td>
			</tr>
			</table>	
		</div>


		<div class="panel panel-info panel-mfw">
		  <!-- Default panel contents -->
		  <div class="panel-heading">Module Firmware: <b>Main</b></div>
			<table class="table table-condensed">
			<tr>
			<td><input type="file" id="bin_mfw_file1" name="bin_mfw_file1"></td>
			</tr>
			</table>	
		</div>

		<div class="panel panel-info panel-mfw">
		  <!-- Default panel contents -->
		  <div class="panel-heading">Module Firmware: <b>Slave</b></div>
			<table class="table table-condensed">
			<tr>
			<td><input type="file" id="bin_mfw_file2" name="bin_mfw_file2"></td>
			</tr>
			</table>	
		</div>

		<div class="panel panel-success panel-dsp">
			  <!-- Default panel contents -->
			  <div class="panel-heading">DSP Firmware</div>

				<table class="table table-condensed">
				<tr>
				<td><input type="file" id="bin_dsp_file" name="bin_dsp_file"></td>
				</tr>
				</table>	
		</div>

		<div class="panel panel-warning panel-config">
		  <!-- Default panel contents -->
		  <div class="panel-heading">Config File</div>

			<table class="table table-condensed">
			<tr>
			<td><input type="file" id="bin_config_file" name="bin_config_file"></td>
			</tr>
			</table>	
		</div>

		<button type="submit" id="btn_package" class="btn btn-lg btn-primary">Package Now !</button>
		<span id="upload"><img src="assets/imgs/upload.gif" width="48"></span>
		<span id="fileinfo" style="color:blue"></span>
        <br><br>
        <img src="assets/imgs/Package-hint.PNG">
	  </div>


    <div class="col-md-5">
    	<div id="package_info">
	    	<center>
	    		<i class="fa fa-spinner fa-spin" style="color: #cfc; font-size: 200px"></i>
	    	</center>
    	</div>
    </div>
	</div>
	</form>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
	function cb_evt(p)
	{
		if ($("#cb_"+ p).is(':checked')) 
		{
			$(".panel-"+p).show();
			$("#btn_package").show();
		}
		else
		{
			$(".panel-"+p).hide();

			//when unchecked, clear selected file.
			if(p=="mfw")
			{
				$("#bin_"+ p +"_file1").val("");
				$("#bin_"+ p +"_file2").val("");
			}
			else
			{
				$("#bin_"+ p +"_file").val("");
			}
		}

		if($("#cb_mfw").is(':checked') == false &&
		   $("#cb_config").is(':checked') == false &&
		   $("#cb_dsp").is(':checked') == false )
		{
			$("#btn_package").hide();
		}
	}

	$(document).ready(function(){
		$("#upload").hide();
		$("#package_info").hide();

		$(".panel-mfw").hide();
		$(".panel-config").hide();
		$(".panel-dsp").hide();
		$("#btn_package").hide();

		$("form").submit(function(evt){	
				// if($("#bin_dsp").val() == "" && $("#bin_mfw").val() =="" && $("#bin_config").val() == "")
				// {
				// 	alert("Please select files first!");
				// 	return false;
				// }

				//verify user selected options!
				if( $("#bin_mfw_file1").val() == "" &&
				    $("#bin_mfw_file2").val() == "" &&
				    $("#bin_dsp_file").val() == "" &&
				    $("#bin_config_file").val() == "" )
				{
						alert("Please select files first!");
						return false;
				}

				$("#upload").show();
				$("#package_info").show();

				//evt.preventDefault();
				// var prod_version = $("#prod_version").val();
				var prod_type = $("#prod_type").val();
				var formData = new FormData($(this)[0]);
				$.ajax({
					url: 'cgi/cgi_dldsp.php?opt=set_package' + "&prod_type=" + prod_type,
					type: 'POST',
					data: formData,
					async: true,
					cache: false,
					contentType: false,
					enctype: 'multipart/form-data',
					processData: false,
					success: function (response) {
						console.log("response of set_package ...");
						console.log(response);

						//fileinfo = response.split(",")
						// alert(fileinfo[0] + ": " + fileinfo[1]);
						// $("#upload").hide();
						// $("#package_info").hide();

						//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
						// $("#fileinfo").html(response);

						$("#fileinfo").html("<span style='font-size:24px'> Packaging ... </span>");
						
						$.ajax({
							url: 'cgi/cgi_dldsp.php?opt=merge_files' + '&up_files=' + response  + "&prod_type=" + prod_type,
							//async: false,
							cache: false,
							contentType: false,
							success: function (res) {
								//fileinfo = response.split(",")
								// alert(fileinfo[0] + ": " + fileinfo[1]);
								//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
								$("#fileinfo").html(res);

								$("#upload").hide();
								$("#package_info").hide();
							}
						});

					}
				});
				return false;
			});


	});
	</script>
</body>
</html>