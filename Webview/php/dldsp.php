<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - Download</title>
</head>
<body>

	<nav class="navbar navbar-default">
	<div class="container-fluid">
		<!-- Brand and toggle get grouped for better mobile display -->
		<div class="navbar-header">
		<button type="button" class="navbar-toggle collapsed" data-toggle="collapse" data-target="#bs-example-navbar-collapse-1" aria-expanded="false">
			<span class="sr-only">Toggle navigation</span>
			<span class="icon-bar"></span>
			<span class="icon-bar"></span>
			<span class="icon-bar"></span>
		</button>
		<a class="navbar-brand" href="#">NPUST-NG</a>
		</div>

		<!-- Collect the nav links, forms, and other content for toggling -->
		<div class="collapse navbar-collapse" id="bs-example-navbar-collapse-1">
		<ul class="nav navbar-nav navbar-right">
			<li><a href="host.php">Host</a></li>
			<li><a href="gpio.php">GPIO</a></li>
			<li><a href="adc.php">ADC</a></li>
			<li><a href="dac.php">DAC</a></li>
			<li><a href="abc.php">ABC</a></li>
			<li><a href="cdm.php">CDM</a></li>
			<li><a href="dsp.php">DSP</a></li>
			<li class="active"><a href="#">Download</a></li>
			<li><a href="debug.php">Debug</a></li>
			<li><a href="settings.php">Settings</a></li>
		</ul>
		</div><!-- /.navbar-collapse -->
	</div><!-- /.container-fluid -->
	</nav>
	
	<div class="row">
	  <div class="col-md-6">
	  <h3>Download</h3>
	  <form>
			<table class="table table-hover table-condensed">
				<tr>
				<td><input type="file" id="binfile" name="binfile"></td>
				<td>
				<button type="submit" id="btn_upload" class="btn btn-success">Submit</button>
				</td>
				</tr>

				<tr>
				<td colspan="2">
					<span id="fileinfo"></span>
					<span id="upload"><img src="assets/imgs/upload.gif" width="48"></span>
				</td>
				</tr>
			</table>
		</form>
	  </div>
	</div>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
	$(document).ready(function(){
		$("#upload").hide();

		//form Submit
		$("form").submit(function(evt){	
				if($("#binfile").val() == "")
				{
					alert("Please select a file first!");
					return false;
				}

				$("#upload").show();
				//evt.preventDefault();
				var formData = new FormData($(this)[0]);
				$.ajax({
					url: 'cgi/cgi_dldsp.php?opt=set_dldsp',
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