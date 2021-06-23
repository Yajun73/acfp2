<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - ABC</title>
</head>
<body>

<?php
$abc_items = [
	['XP', 0],
	['XI', 1],
	['XQ', 2],
	['YP', 3],
	['YI', 4],
	['YQ', 5],
];

?>
	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>

	<div class="row">
	  <div class="col-md-3">
	  		<h3>Servive</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>service</td>
					<td>
						<select id="abc_service" style="width:200px; height:30px">
							<option value=0>Off</option>
							<option value=1>On</option>
						</select>
					</td>
				</tr>
				<tr>
					<td colspan="2">
					<button id="abc_service_btn" class="btn btn-primary">Set</button>
					</td>
				</tr>	
				</table>	

				<h3>Setting</h3>
				<table class="table table-hover table-condensed">
				<tr>
					<td>freq_idx</td>
					<td>
						<!--
						<input id="freq_idx" type="text">
						-->
						<select id="freq_idx" style="width:200px; height:30px">
							<option value=0>28, 21, 12, 84</option>
							<option value=1>35, 14, 10, 70</option>
							<option value=2>40, 24, 15, 120</option>
							<option value=3>45, 30, 18, 90</option>
							<option value=4>45, 36, 20, 180</option>
							<option value=5>56, 42, 24, 168</option>
							<option value=6>63, 18, 14, 212</option>
							<option value=7>70, 28, 20, 140</option>
							<option value=8>70, 30, 21, 210</option>
							<option value=9>75, 50, 30, 150</option>
							<option value=10>80, 48, 30, 240</option>
							<option value=11>84, 63, 36, 252</option>
							<option value=12>90, 60, 36, 180</option>
							<option value=13>99, 22, 18, 198</option>
						</select>
					</td>
				</tr>
				<tr>
					<td>ampl</td>
					<td>
						<input id="ampl" type="text">
					</td>
				</tr>
				<tr>
					<td>theta</td>
					<td>
						<input id="theta" type="text">
					</td>
				</tr>
				<tr>
					<td>iter</td>
					<td>
						<input id="iter" type="text">
					</td>
				</tr>
				<tr>
					<td  colspan="2">
					<button id="abc_settings_btn" class="btn btn-primary">Set</button>
					</td>
				</tr>	
				</table>	

	  		<h3>Algo</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>algo</td>
					<td>
						<select id="abc_algo" style="width:200px; height:30px">
							<option value=0>PID</option>
							<option value=1>Butterfly</option>
						</select>
					</td>
				</tr>
				<tr>
					<td colspan="2">
					<button id="abc_algo_btn" class="btn btn-primary">Set</button>
					</td>
				</tr>	
			</table>


	  		<h3>Dither</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>dither #1</td>
					<td><span id="abc_dither_1">--</span></td>
				</tr>
				<tr>
					<td>dither #2</td>
					<td><span id="abc_dither_2">--</span></td>
				</tr>
			</table>

			<table class="table table-hover table-condensed">
				<tr>
					<td>
						<select id="abc_dither_ch" style="width:100px; height:30px">
							<option value=0>Dither #1</option>
							<option value=1>Dither #2</option>
						</select>
					</td>
					<td>
						<select id="abc_dither_ph" style="width:100px; height:30px">
							<option value=0>XP</option>
							<option value=1>XI</option>
							<option value=2>XQ</option>
							<option value=3>YP</option>
							<option value=4>YI</option>
							<option value=5>YQ</option>
						</select>
					</td>
				</tr>
				<tr>
					<td colspan="4">
					<button id="abc_dither_set_btn" class="btn btn-primary">Set</button>
					<button id="abc_dither_get_btn" class="btn btn-success">Get</button>
					</td>
				</tr>	
			</table>
			
			<h3>Dither Status</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>status</td>
					<td>
						<select id="abc_dither" style="width:200px; height:30px">
							<option value=0>disable</option>
							<option value=1>enable</option>
						</select>
					</td>
				</tr>
				<tr>
					<td colspan="2">
					<button id="abc_dither_btn" class="btn btn-primary">Set</button>
					</td>
				</tr>
			</table>

			<h3>Demod</h3>
			<table class="table table-hover table-condensed">
				<tr>
					<td>sin</td>
					<td><span id="abc_demod_sin">---</span></td>
				</tr>
				<tr>
					<td>cos</td>
					<td><span id="abc_demod_cos">---</span></td>
				</tr>
				<tr>
					<td colspan="2">
					<button id="abc_demod_btn" class="btn btn-success">Get</button>
					</td>
				</tr>
			</table>

	  	</div>

		<div class="col-md-9">
		<!-- inseert charts begin-->
		<!-- <div id="jqChart" style="width: 980px; height: 350px;"></div> -->
		<!-- inseert charts end-->
		<span>
			<span style="font-size:22;padding-top:20px">PID Setting</span>
			<!--
			<button id="btn_pid_get_all" class="btn btn-success pull-right" style="margin-bottom:5px">
			Get all
			</button>
			-->
		</span>
		<table id="t_abc_pid" class="table table-hover table-condensed">
				<tr>
					<th>Name</th>
					<th>Index</th>
					<th>P</th>
					<th>I</th>
					<th>D</th>
					<th>I_MIN</th>
					<th>I_MAX</th>
					<th>Polarity</th>
					<th>Method</th>
					<th>Step</th>
					<th>Target</th>
					<th>Theta</th>
					<th>Operate</th>
				</tr>		
				
				<?php 
					foreach ($abc_items as $key => $value) {
				?>
					<tr>
						<?php 
							foreach ($value as $abc_item) {
						?>
						<td>
							<?php echo $abc_item; ?>
						</td>
						<?php		
							}
						?>
						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_p_val_'. $key ?>">
						</td>
						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_i_val_'. $key ?>">
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_d_val_'. $key ?>">
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_i_min_val_'. $key ?>">
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_i_max_val_'. $key ?>">
						</td>
		
						<td>
							<!--
							<input style="width:60px" type="text" id="<//?php echo 'abc_polarity_val_'. $key ?>">
							-->
							<select id="<?php echo 'abc_polarity_val_'. $key ?>" style="width:60px;">
								<option value=0>-1</option>
								<option value=1>+1</option>
							</select>
						</td>

						<td>
							<select id="<?php echo 'abc_method_val_'. $key ?>" style="width:60px;">
								<option value=0>0</option>
								<option value=1>1</option>
								<option value=2>2</option>
							</select>
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_step_val_'. $key ?>">
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_target_val_'. $key ?>">
						</td>

						<td>
							<input style="width:60px" type="text" id="<?php echo 'abc_theta_val_'. $key ?>">
						</td>


						<td>				
							<button class="btn btn-success" onClick="btn_abc_pid_get(<?php echo $key?>)">
							Get
							</button>
							&nbsp;&nbsp;
							<button class="btn btn-primary" onClick="btn_abc_pid_set(<?php echo $key?>)">
							Set
							</button>
		
						</td>
					</tr>
				<?php
					}
				?>
			</table>
		</div>
	</div>

	<nav class="navbar navbar-default">
	<p class="text-center" style="margin-top:15px; color:#ccc">
		NeoPhotonics &copy; <?php echo date("Y") ?> 
	</p>
	</nav>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/jqchart.js"></script>	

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
		function btn_abc_pid_set(idx)
		{
			abc_p_val 		= $("#abc_p_val_" + idx).val();
			abc_i_val 		= $("#abc_i_val_" + idx).val();
			abc_d_val 		= $("#abc_d_val_" + idx).val();
			abc_i_min_val 		= $("#abc_i_min_val_" + idx).val();
			abc_i_max_val 		= $("#abc_i_max_val_" + idx).val();
			abc_polarity_val = $("#abc_polarity_val_" + idx).val();
			abc_step_val 	= $("#abc_step_val_" + idx).val();
			abc_method_val 	= $("#abc_method_val_" + idx).val();
			abc_target_val 	= $("#abc_target_val_" + idx).val();
			abc_theta_val 	= $("#abc_theta_val_" + idx).val();
		
			// if(dac_phy_val=="")
			// {
			// 	alert("Invalid value.");
			// 	return false;
			// }

			url = "cgi/cgi_abc.php?opt=set_abc_pid" + "&idx=" + idx + "&abc_p_val=" + abc_p_val+ "&abc_i_val=" + abc_i_val+ "&abc_d_val=" + abc_d_val+ "&abc_i_min_val=" + abc_i_min_val+ "&abc_i_max_val=" + abc_i_max_val+ "&abc_polarity_val=" + abc_polarity_val+ "&abc_step_val=" + abc_step_val+ "&abc_method_val=" + abc_method_val + "&abc_target_val=" + abc_target_val + "&abc_theta_val=" + abc_theta_val;

			$.get(url, function(data, status){
				if(data == "connect_error")
				{
					//alert("connect_error");
					$("#info_bar_text").html("COM port connect error ...");
					$("#info_bar").show();
					location.href="#info_bar";
					return false;
				}
				console.log(data)
			});
		}
	//---------------------------------------------------------------------
	//chart
	   var data1 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
	   var data2 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
	   var data3 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
   	   var data4 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
	   var data5 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];
	   var data6 = [[0,0],[1,0],[2,0],[3,0],[4,0],[5,0],[6,0],[7,0],[8,0],[9,0]];

        var i = 11;

        function updateChart() {
			url = "cgi/cgi_abc.php?opt=get_abc_chart_data";
			$.get(url, function(data, status){
				//console.log(data);
				// d = JSON.parse(data)
				d = data.split(",");
		
				data1.splice(0, 1);
				data1.push([i, d[0]]);

				data2.splice(0, 1);
				data2.push([i, d[1]]);

				data3.splice(0, 1);
				data3.push([i, d[2]]);

				data4.splice(0, 1);
				data4.push([i, d[3]]);

				data5.splice(0, 1);
				data5.push([i, d[4]]);

				data6.splice(0, 1);
				data6.push([i, d[5]]);
				i = i + 1;
				$('#jqChart').jqChart('update');

				setTimeout("updateChart()", 12500);
			});
        }
	//---------------------------------------------------------------------
	function btn_get_service()
	{
		url = "cgi/cgi_abc.php?opt=get_abc_service";
		$.get(url, function(data, status){
			//console.log(data)
			// d = JSON.parse(data)
			$('#abc_service').val( data ).prop('selected',true);
		});
	}

	function btn_get_setting()
	{
		url = "cgi/cgi_abc.php?opt=get_abc_setting";
		$.get(url, function(data, status){
			//console.log(data)
			d = JSON.parse(data)
			console.log(d)
			//$('#freq_idx').val( d[0] );
			$('#freq_idx').val( d[0] ).prop('selected',true);
			$('#ampl').val( d[1] );
			$('#theta').val( d[2] );
			$('#iter').val( d[3] );
		});
	}

	function btn_get_algo()
	{
		url = "cgi/cgi_abc.php?opt=get_abc_algo";
		$.get(url, function(data, status){
			//console.log(data)
			// d = JSON.parse(data)
			$('#abc_algo').val( data ).prop('selected',true);
		});
	}

	function btn_abc_pid_get(idx)
	{
		url = "cgi/cgi_abc.php?opt=get_abc_pid" + "&idx=" + idx;
		$.get(url, function(data, status){
			if(data == "connect_error")
			{
				//alert("connect_error");
				$("#info_bar_text").html("COM port connect error ...");
				$("#info_bar").show();
				location.href="#info_bar";
				return false;
			}
			//console.log(data)
			//cells = data.split(",");
			d = JSON.parse(data)
			console.log(d)

			$("#abc_p_val_" + idx).val(d[0]);
			$("#abc_i_val_" + idx).val(d[1]);
			$("#abc_d_val_" + idx).val(d[2]);
			$("#abc_i_min_val_" + idx).val(d[3]);
			$("#abc_i_max_val_" + idx).val(d[4]);
			//$("#abc_polarity_val_" + idx).val(d[5]);
			$("#abc_polarity_val_" + idx).val( d[5] ).prop('selected',true);
			$("#abc_step_val_" + idx).val(d[6]);
			$("#abc_method_val_" + idx).val(d[7]);
			$("#abc_target_val_" + idx).val(d[8]);
			$("#abc_theta_val_" + idx).val(d[9]);
			
		});
	}

	function btn_get_dither_set()
	{
		url = "cgi/cgi_abc.php?opt=get_abc_dither_set";
		$.get(url, function(data, status){
			//console.log(data)
			d = data.split(",")
			console.log(d)
			if(d.length > 2)
			{
				$('#abc_dither_1').html( '---' );
				$('#abc_dither_2').html( '---' );
			}
			else
			{
				$('#abc_dither_1').html( d[0] );
				$('#abc_dither_2').html( d[1] );
			}

		});
	}

	function btn_get_dither()
	{
		url = "cgi/cgi_abc.php?opt=get_abc_dither";
		$.get(url, function(data, status){
			//console.log(data)
			// d = JSON.parse(data)
			$('#abc_dither').val( data ).prop('selected',true);
		});
	}

	function get_pid_all()
	{
		btn_abc_pid_get(0);
		btn_abc_pid_get(1);
		btn_abc_pid_get(2);
		btn_abc_pid_get(3);
		btn_abc_pid_get(4);
		btn_abc_pid_get(5);
	}

	$(document).ready(function(){
		check_connect_status();

		btn_get_service();
		btn_get_setting();
		btn_get_algo();
		// get_pid_all();
		btn_get_dither_set();
		btn_get_dither();

		/*-----------------------------------------------------*/
		//render chart.
		// $('#jqChart').jqChart({
		// 	title: { text: ' ' },
		// 	border: {
		// 		cornerRadius: 10,
		// 		lineWidth: 1,
		// 		strokeStyle: '#eee'
		// 		},
		// 	axes: [
		// 		{
		// 			location: 'left',
		// 			majorGridLines: 
		// 			{
		// 				lineWidth: 1,
		// 				strokeStyle: '#eee',
		// 				interval: 10
		// 			},
		// 			minorGridLines: 
		// 			{
		// 				lineWidth: 1,
		// 				strokeStyle: 'green',
		// 				strokeDashArray: [2, 2],
		// 				interval: 5
		// 			}
		// 		}],
		// 	legend: {
		// 		visible: true,
		// 		allowHideSeries: true,
		// 		location : 'bottom',
		// 	},
		// 	shadows: {
		// 		enabled: false
		// 	},
		// 	// watermark: {
		// 	// 	text: 'neophotonics.com',
		// 	// 	fillStyle: '#ccc',
		// 	// 	font: '16px sans-serif',
		// 	// 	hAlign: 'right',
		// 	// 	vAlign: 'bottom'
		// 	// },
		// 	series: [
		// 				{
		// 					title: 'XP',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data1
		// 				},
		// 				{
		// 					title: 'XI',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data2
		// 				},
		// 				{
		// 					title: 'XQ',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data3
		// 				},
		// 				{
		// 					title: 'YP',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data4
		// 				},
		// 				{
		// 					title: 'YI',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data5
		// 				},
		// 				{
		// 					title: 'YQ',
		// 					type: 'Spline',
		// 					lineWidth: 1,
		// 					markers: {size: 3},
		// 					data: data6
		// 				},
		// 			]
		// });

		// updateChart();
		
		/*------------------------------------------------------*/

		$("#abc_service_btn").click(function(){
				abc_service_val 	= $("#abc_service").val();
				url = "cgi/cgi_abc.php?opt=set_abc_service" + "&abc_service_val=" + abc_service_val;
				$.get(url, function(data, status){
					console.log(data)
				});
			});

		$("#abc_dither_btn").click(function(){
				abc_dither_val	= $("#abc_dither").val();
				url = "cgi/cgi_abc.php?opt=set_abc_dither" + "&abc_dither_val=" + abc_dither_val;
				$.get(url, function(data, status){
					console.log(data)
				});
			});


		$("#abc_settings_btn").click(function(){
				abc_freq_idx_val 	= $("#freq_idx").val();
				abc_ampl_val 		= $("#ampl").val();
				abc_theta_val 		= $("#theta").val();
				abc_iter_val 		= $("#iter").val();
				//alert(abc_freq_idx_val);
				url = "cgi/cgi_abc.php?opt=set_abc_setting" + "&abc_freq_idx_val=" + abc_freq_idx_val + "&abc_ampl_val=" + abc_ampl_val+ "&abc_theta_val=" + abc_theta_val+ "&abc_iter_val=" + abc_iter_val;

				$.get(url, function(data, status){
					console.log(data)
				});
			});

			$("#abc_algo_btn").click(function(){
				abc_algo_val = $("#abc_algo").val();
				url = "cgi/cgi_abc.php?opt=set_abc_abc_algo" + "&abc_algo_val=" + abc_algo_val;
				$.get(url, function(data, status){
					console.log(data)
				});
			});

		$('#btn_pid_get_all').click(function(){
			get_pid_all();
		});

		$("#abc_dither_set_btn").click(function(){
				abc_dither_ch 	= $("#abc_dither_ch").val();
				abc_dither_ph 	= $("#abc_dither_ph").val();

				url = "cgi/cgi_abc.php?opt=set_abc_dither_set" + "&abc_dither_ch=" + abc_dither_ch + "&abc_dither_ph=" + abc_dither_ph;

				$.get(url, function(data, status){
					console.log(data);
					btn_get_dither_set();
				});
			});


		$("#abc_dither_get_btn").click(function(){
				btn_get_dither_set();
			});

			
		$("#abc_demod_btn").click(function(){
				url = "cgi/cgi_abc.php?opt=get_abc_demod";
				$.get(url, function(data, status){
					//console.log(data)
					d = data.split(",")
					console.log(d)
					$('#abc_demod_sin').html( d[0] );
					$('#abc_demod_cos').html( d[1] );
				});
			});

			

	});

	</script>
</body>
</html>