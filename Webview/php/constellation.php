<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - Constellation</title>
</head>

<body>

	<?php include 'menu.php' ?>

	<!-- 	<h1>Settings</h1> -->
	<div class="row">

	  <div class="col-md-6">
			<center>
			<h3>FCR Output Capture</h3>

			<!-- <img id="img_fcr_capture" width="100%" src="constellation_demo.png"> -->

			<img id="img_fcr_capture"  width="100%" src="holder.js/600x320">

			<br><br>
			<button id="btn_fcr_capture_show" class="btn btn-success">Show</button>
			&nbsp;&nbsp;&nbsp;&nbsp;

			<button id="btn_fcr_capture_show_auto" class="btn btn-primary">Auto Capture</button>
			&nbsp;&nbsp;&nbsp;&nbsp;
			<button id="btn_fcr_capture_show_stop" class="btn btn-primary">Stop</button>
			&nbsp;&nbsp;&nbsp;&nbsp;
			<button id="btn_fcr_empty_cache" class="btn btn-warning">Empty Cache</button>

	  		</center>
	  </div>

	  <div class="col-md-6">
			<center>
			<h3>ADC Output Capture</h3>

			<!-- <img id="img_adc_capture" width="100%" src="constellation_demo.png"> -->

			<img id="img_adc_capture"  width="100%" src="holder.js/600x320">

			<br><br>
			<button id="btn_adc_capture_show" class="btn btn-success">Show</button>
			&nbsp;&nbsp;&nbsp;&nbsp;

			<button id="btn_adc_capture_show_auto" class="btn btn-primary">Auto Capture</button>
			&nbsp;&nbsp;&nbsp;&nbsp;
			<button id="btn_adc_capture_show_stop" class="btn btn-primary">Stop</button>
			&nbsp;&nbsp;&nbsp;&nbsp;
			<button id="btn_adc_empty_cache" class="btn btn-warning">Empty Cache</button>

			</center>
	  </div>
	</div>

	<br><br>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
		var fcr_t; 
		var adc_t;

		function fcr_capture_show()
		{
			$("#img_fcr_capture").prop('src', 'assets/imgs/upload.gif');

			// console.log("btn_fcr_capture_show...");
			url = "cgi/cgi_constellation.php?opt=btn_fcr_capture_show";

			$.get(url, function(data, status){
				console.log(data);
				$("#img_fcr_capture").attr('src', data);

			});	
		}

		function auto_fcr() {
			fcr_capture_show();
			fcr_t = setTimeout(auto_fcr, 15000); //15s
		}


		function adc_capture_show()
		{
			$("#img_adc_capture").prop('src', 'assets/imgs/upload.gif');

			// console.log("btn_adc_capture_show...");
			url = "cgi/cgi_constellation.php?opt=btn_adc_capture_show";

			$.get(url, function(data, status){
				console.log(data);
				$("#img_adc_capture").attr('src', data);
			});	
		}

		function auto_adc() {
			adc_capture_show();
			adc_t = setTimeout(auto_adc, 20000); //20s
		}


		$(document).ready(function(){

			$("#btn_fcr_capture_show").click(function(){
				fcr_capture_show();
			});

			$("#btn_fcr_capture_show_auto").click(function(){
				auto_fcr();
			});

			$("#btn_fcr_capture_show_stop").click(function(){
				clearTimeout(fcr_t);
			});

			$("#btn_fcr_empty_cache").click(function(){
				console.log('start empty ...');

				url = "cgi/cgi_constellation.php?opt=btn_empty_cache";

				$.get(url, function(data, status){
					console.log(data);
				});	

			});

			//------------------------------------------------------------------------

			$("#btn_adc_capture_show").click(function(){
				adc_capture_show();
			});

			$("#btn_adc_capture_show_auto").click(function(){
				auto_adc();
			});

			$("#btn_adc_capture_show_stop").click(function(){
				clearTimeout(adc_t);
			});

			$("#btn_adc_empty_cache").click(function(){
				console.log('start empty ...');

				url = "cgi/cgi_constellation.php?opt=btn_empty_cache";

				$.get(url, function(data, status){
					console.log(data);
				});	

			});


		});
	</script>

</body>
</html>