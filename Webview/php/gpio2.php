<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - GPIO</title>
</head>
<body>


<?php
$gpio1_items = 
[
	'GLB_ALARM'		=> 0,
	'RX_LOS'		=> 0,
	'MOD_ABS'		=> 0,
	'PRG_ALRM1'		=> 0,
	'PRG_ALRM2'		=> 0,
	'PRG_ALRM3'		=> 0 ,
	'IN_DESERVED1' => 0,
	'IN_DESERVED2' => 0
];

$gpio2_items = [
	'MCU_PRG_CNTL1' => 1, 
	'MCU_PRG_CNTL2' => 1,
	'MCU_PRG_CNTL3' => 1,
	'MCU_PRTADR0' => 1,  
	'MCU_PRTADR1' => 1,
	'MCU_PRTADR2' => 1,
	'IO_ENABLE' => 1,
	'MCU_TX_DIS' => 1,
	'MCU_MOD_LOPWR' => 1,
	'SPI_CS' => 1,
	'MCU_MOD_RSTN' => 1,
	'SWD_OE' => 1,
	'SWD_SELECT' => 1,
	'MCU_BM_MAIN' => 1,
	'CFP_PWROFF_MCU' => 1,
	'MCU_BM_ABC' => 1,
	'USB_DIS' => 1,
	'P3V3_HOST_LED' => 1,
	'SPI_CS1_FLASH' => 1,
	'OUT_DESERVED2' =>1
];


$gpio3_items = [
	'USB_PG' =>0,    
	'RX_TRACE_AMP_ADC' =>0,
	'P3V3_CFP' =>0,
	'P3V3_HOST' =>0,
	'P1V2_MDIO' =>0,
	'P5V5' =>0,
	'MODULE_CASE_TEMP1' =>0,
	'MODULE_CASE_TEMP2' =>0,
	'MODULE_CASE_TEMP3' =>0,
	'MOD_P3V3_IMON' =>0,
	'PCBA_TEMP' =>0,
]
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
	  <div class="col-md-4">
	  		<h3>GPIO - host</h3>
			<table class="table table-hover table-condensed">

				<?php 
					foreach ($gpio1_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'gpio1_'. $key ?>">
							</span>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<?php if($value ==1) {?>
							<input  name = "cb_gpio1" onclick="cb_gpio1_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_gpio1_'. $key ?>" type="checkbox">
							<?php } ?>
						</td>
					</tr>
				<?php		
					}
				?>

				<tr>
					<td colspan="2">
						<button class="btn btn-success" id="btn_get_main">
						Get
						<i id="btn_get_gpio1_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
			</table>
	  </div>
	  <div class="col-md-4">
	  	<table class="table table-hover table-condensed">

				<?php 
					foreach ($gpio2_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'gpio2_'. $key ?>">
							</span>
							<?php if($value ==1) {?>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<input  name = "cb_gpio2" onclick="cb_gpio2_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_gpio2_'. $key ?>" type="checkbox">
							<?php } ?>
						</td>
					</tr>
				<?php		
					}
				?>

				<tr>
					<td colspan="2">
						<button class="btn btn-success" id="btn_get_abc">
						Get
						<i id="btn_get_gpio2_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
			</table>
	  </div>
	  <div class="col-md-4">
	  	<table class="table table-hover table-condensed">

				<?php 
					foreach ($gpio3_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'gpio3_v1_'. $key ?>">
							</span>
						</td>

						<td>
							<span id="<?php echo 'gpio3_v2_'. $key ?>">
							</span>
						</td>
					</tr>
				<?php		
					}
				?>

				<tr>
					<td colspan="3">
						<button class="btn btn-success" id="btn_get_ioexpander">
						Get
						<i id="btn_get_gpio3_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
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

		function cb_gpio1_evt(idx)
		{
			if ($("#cb_gpio1_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_host.php?opt=set_gpio1",
			{
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
				$("#gpio1_" + idx).html(val);
			});
		}
			
		function cb_gpio2_evt(idx)
		{
			if ($("#cb_gpio2_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_host.php?opt=set_gpio2",
			{
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
				$("#gpio2_" + idx).html(val);
			});
		}

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();
			$("#btn_get_gpio1_loading").hide();
			$("#btn_get_gpio2_loading").hide();
			$("#btn_get_gpio3_loading").hide();

			function get_gpio1()
			{
				url = "cgi/cgi_host.php?opt=get_gpio1"
				$.get(url, function(data, status){
					//alert("数据: " + d.ccc + "\n状态: " + status);
					//alert("数据: " + data.split('').reverse().join('') + "\n状态: " + status);
					if(data == "connect_error")
					{
						//alert("connect_error");
						$("#info_bar_text").html("COM port connect error ...");
						$("#info_bar").show();
						location.href="#info_bar";
						return false;
					}

					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						$("#gpio1_" + index).html(value);
						if(value == 1)
							$("#cb_gpio1_" + index).prop("checked", true);
						else
							$("#cb_gpio1_" + index).prop("checked", false);						
					});
					$("#btn_get_gpio1_loading").hide();
				});
			}

			function get_gpio2()
			{
				url = "cgi/cgi_host.php?opt=get_gpio2"
				$.get(url, function(data, status){
					if(data == "connect_error")
					{
						//alert("connect_error");
						$("#info_bar_text").html("COM port connect error ...");
						$("#info_bar").show();
						location.href="#info_bar";
						return false;
					}

					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						$("#gpio2_" + index).html(value);
						if(value == 1)
							$("#cb_gpio2_" + index).prop("checked", true);
						else
							$("#cb_gpio2_" + index).prop("checked", false);
					});
					$("#btn_get_gpio2_loading").hide();
				});
			}

			function get_gpio3()
			{
				url = "cgi/cgi_host.php?opt=get_gpio3"
				$.get(url, function(data, status){
					if(data == "connect_error")
					{
						//alert("connect_error");
						$("#info_bar_text").html("COM port connect error ...");
						$("#info_bar").show();
						location.href="#info_bar";
						return false;
					}

					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						v = value.split(' ')

						$("#gpio3_v1_" + index).html(v[0]);
						$("#gpio3_v2_" + index).html(v[1]);

						// if(value == 1)
						// 	$("#cb_gpio3_" + index).prop("checked", true);
						// else
						// 	$("#cb_gpio3_" + index).prop("checked", false);

					});
					$("#btn_get_gpio3_loading").hide();
				});
			}

			$("#btn_get_main").click(function () {
				$("#btn_get_gpio1_loading").show();
				get_gpio1();
			});

			$("#btn_get_abc").click(function () {
				$("#btn_get_gpio2_loading").show();
				get_gpio2();
			});

			$("#btn_get_ioexpander").click(function () {
				$("#btn_get_gpio3_loading").show();
				get_gpio3();
			});

		});

	</script>
</body>
</html>