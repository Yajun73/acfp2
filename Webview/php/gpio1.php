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

$power_items = [
	'LN_BIAS_EN'=>1,
	'3V3_ADCDAC_EN'=>1,
	'3V3_ADCDAC_EN'=>1,
	'N5V2D_EN'=>1,
	'ICR_TIA_EN'=>1,
	'3V3_ITLA_EN'=>1,
	'DSP_REFCLK_PWR_EN'=>1,
	'DSP_VDDIO18_EN'=>1,
	'DSP_VDD_EN'=>1,
	'DSP_VDDA_EN'=>1,
	'DSP_VDDA18_EN'=>1,
	'DSP_VDDM_EN'=>1,
	'DRV_VD1_3V3_EN'=>1,
	'DRV_5V_EN'=>1,
	'DRV_5V_EN'=>1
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

	<h1>GPIO Info</h1>
	<div class="row">
	  <div class="col-md-4">
	  	<h3>Power</h3>
			<table class="table table-hover table-condensed">

				<?php 
					foreach ($power_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'power_'. $key ?>">
							</span>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<?php if($value ==1) {?>
							<input  name = "cb_power" onclick="cb_power_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_power_'. $key ?>" type="checkbox">
							<?php } ?>
						</td>
					</tr>
				<?php		
					}
				?>

				<tr>
					<td colspan="2">
						<button class="btn btn-success" id="btn_get_power">
						Get
						<i id="btn_get_power_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
			</table>

	  </div>
	  <div class="col-md-4">
	  </div>
	  <div class="col-md-4">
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

		function cb_power_evt(idx)
		{
			if ($("#cb_power_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_gpio.php?opt=set_gpio_power",
				{
					idx:idx,
					val:val
				},
			    function(data,status){
				console.log("data: " + data);
				$("#power_" + idx).html(val);
			});
		}
			
		

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();
			$("#btn_get_power_loading").hide();

			function get_gpio_power()
			{
				url = "cgi/cgi_gpio.php?opt=get_gpio_power"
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
						$("#power_" + index).html(value);
						if(value == 1)
							$("#cb_power_" + index).prop("checked", true);
						else
							$("#cb_power_" + index).prop("checked", false);						
					});
					$("#btn_get_power_loading").hide();
				});
			}

			$("#btn_get_power").click(function () {
				$("#btn_get_power_loading").show();
				get_gpio_power();
			});

		});

	</script>
</body>
</html>