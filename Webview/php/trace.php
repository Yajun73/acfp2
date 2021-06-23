<!-- <html> -->
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - CDM</title>
</head>

<body>

	<?php include 'menu.php' ?>

	<div class="row">

	  <div class="col-md-3">
	  	<h3>Trace Tone</h3>

		<table class="table table-condensed">
			<tr>
				<td>
				 Frequency (kHz)
				</td>
				<td class="display_resp">
				<span id="freq_txt">---</span>
				</td>
				<td>
				<button id="btn_get_freq" class="btn btn-success">Get</button>
				</td>
			</tr>

			<tr>
				<td>
				</td>
				<td>
				<input type="text" id="freq_set_p1" style="width:80px; height:30px">
				</td>
				<td>
				<button id="btn_set_freq" class="btn btn-primary">Set</button>
				</td>
			</tr>
		</table>
	  </div>

	  <div class="col-md-9">

		<div id="jqChart" style="width: 980px; height: 350px;"></div>

		<button class="btn btn-success" id="btn_jqChart">
		<i class="fa fa-bar-chart"></i>
		Get Data
		</button>
	  </div>
	</div>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/jqchart.js"></script>	

	<script type="text/javascript">
	    // var data1 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
		var data1;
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


		//chart
		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			$("#btn_get_freq").click(function(){
				console.log("btn_get_freq...");
				url = "cgi/cgi_trace.php?opt=btn_get_freq";
				$.get(url, function(data, status){
					console.log(data);
					$("#freq_txt").html(data);
				});
			});

			$("#btn_set_freq").click(function(){
				var freq_set_p1 =  $("#freq_set_p1").val();

				console.log("btn_set_freq...");
				url = "cgi/cgi_trace.php?opt=btn_set_freq" + "&freq_set_p1=" + freq_set_p1;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_jqChart").click(function(){
				console.log('charts ...');
				url = "cgi/cgi_trace.php?opt=btn_get_charts";
				$.get(url, function(data, status){
					// console.log(data);
					// $("#freq_txt").html(data);
					data1 = eval("("+data+")");
					console.log(data1);


					//render chart.
					$('#jqChart').jqChart({
						title: { text: ' ' },
						border: {
							cornerRadius: 10,
							lineWidth: 1,
							strokeStyle: '#eee'
							},
						axes: [
							{
								location: 'left',
								majorGridLines: 
								{
									lineWidth: 1,
									strokeStyle: '#eee',
									interval: 10
								},
								minorGridLines: 
								{
									lineWidth: 1,
									strokeStyle: 'green',
									strokeDashArray: [2, 2],
									interval: 5
								}
							}],
						legend: {
							visible: true,
							allowHideSeries: true,
							location : 'bottom',
						},
						shadows: {
							enabled: false
						},
						watermark: {
							text: 'neophotonics.com',
							fillStyle: '#ccc',
							font: '16px sans-serif',
							hAlign: 'right',
							vAlign: 'bottom'
						},
						series: [
									{
										title: 'data',
										type: 'Spline',
										lineWidth: 0.8,
										markers: {size: 3},
										data: data1
									},
								]
					});

				});
			});

		

		});
	</script>

</body>
</html>