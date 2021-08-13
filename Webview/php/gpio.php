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
$main_items = 
[
	// 'RX_SFF_0'		=> 0, //readonly
	// 'PRG_CNTL1'		=> 0,
	// 'PRG_CNTL3'		=> 0,
	// 'RX_LOS'		=> 1,
	// 'CT_LAS_OFF_0'	=> 0,
	// 'PRG_CNTL2'		=> 0,
	// 'LOW_PWR'		=> 0,
	// 'TX_DIS'		=> 0,
	// 'GLB_ALRM_N'	=> 1,
	// 'DSP_RST_N'		=> 1,
	// 'PS_EN'			=> 1,
	// 'IO_EXP_RST'	=> 1,
	// 'MCU1_OUT_RST_N'=> 1,
	// 'MCU1_SPI0_CS2'	=> 1,
	// 'MCU1_SPI1_CS'	=> 1,
	// 'MCU1_SPI0_CS1'	=> 1
    
        // 'RX_SFF_0' => 0,
        // 'RX_SFF_1' => 0,
        // 'RX_SFF_2' => 0,
        // 'CLK_SEC' => 1,
        // 'PRG_CNTL2' => 0,
        // 'LINE_LOS' => 0,
        // 'LOW_PWR' => 0,
        // 'TX_DIS' => 0,
        // 'RX_SFF_3' => 0,
        // 'RX_LOS' => 1,
        // 'MCU1_SPI1_CS' => 1,
        // 'PRG_CNTL1' => 0,
        // 'PS_EN' => 1,
        // 'IO_EXP_RST' => 1,
        // 'MCU1_OUT_RST_N' => 1,
        // 'PRG_CNTL3' => 0,
        // 'GLB_ALRM_N' => 1,
        // 'MCU1_SPI_CS_EN0' => 1,
        // 'MCU1_SPI_CS_EN1' => 1
    
		'DSP_CS' => 1,
		'RX_SSF_0_1' => 1,
		'RX_SSF_2_3' => 1,
		'CLK_SEC' => 1,
		'DSP_GPIO0' => 1,
		'DSP_GPIO1' => 1,
		'LINE_LOS' => 1,
		'MCU_INT_MAIN' => 1,
		'MCU_INT2_MAIN' => 1,
		'PRG_CNTL2' => 1,
		'MCU1_SPI2_CS2' => 1,
		'LOW_PWR_MAIN' => 1,
		'RX_LOS' => 1,
		'MCU1_SPI2_CS1' => 1,
		'GLB_ALRM_N' => 1,
		'BER_THD_ALRM' => 1,
		'INNER_RST1' => 1,
		'MCU1_SPI2_CS3' => 1,
		'EN_PS' => 1,
		'TX_DIS' => 1,
		'EN_3V3_TEC' => 1,
		'EN_3V3_DRV' => 1,
		'EN_3V3_ICR' => 1,
		'ITLA_OIF_RST_N' => 1
];

$abc_items = [
	// 'EN_4V_DRV'		=> 1,
	// 'POT_RST_N'		=> 1,
	// 'EN_12V_Y'		=> 1,
	// 'EN_3V3_ICR'	=> 1,
	// 'ICR_SD_N'		=> 1,
	// 'EN_5V_TX'		=> 1,
	// 'EN_12V_X'		=> 1,
	// 'EN_3V3_DRV'	=> 1,
	// 'PWR_GOOD'		=> 0,
	// 'MGC_AGC_SEL'	=> 1,
	// 'EN_5V_RX'		=> 1,
	// 'UMOD_SPI_RST'	=> 1,
	// 'N5V2_EN'		=> 1,
	// 'MCU_INT'		=> 0
    
    // 'MCU2_SPI0_CS' => 1,
    // 'EN_DSP_VDD18' => 1,
    // 'EN_DSP_VDD' => 1,
    // 'EN_4V_DRV' => 1,
    // 'POT1_RST_N' => 1,
    // 'EN_DSP_VDDA' => 1,
    // 'MCU2_SPI1_CS' => 1,
    // 'EN_3V3_ICR' => 1,
    // 'UMOD_SPI_RST' => 1,
    // 'EN_5V_TX' => 1,
    // 'EN_15V' => 1,
    // 'EN_3V3_DRV' => 1,
    // 'EN_DSP_VDDA12' => 1,
    // 'LOW_PWR_ABC' => 1,
    // 'EN_5V_RX' => 1,
    // 'EN_DSP_VDDM' => 1,
    // 'EN_N4V' => 1,
    // 'ICR_SD_N' => 1,
    // 'MGC_AGC_SEL' => 1,
    // 'MCU_INT' => 1

	'PRG_CNTL1' => 1,
	'PRG_CNTL3' => 1,
	'INNER_RST2' => 1,
	'PRG_ALRM1' => 1,
	'PRG_ALRM2' => 1,
	'PRG_ALRM3' => 1,
	'MCU2_SPI0_CS' => 1,
	'DSP_RST_N' => 1,
	'ITLA_DIS' => 1,
	'ITLA_OIF_MODSEL' => 1,
	'AD5272_RST_N' => 1,
	'ITLA_OIF_SRQ_N' => 1,
	'EN_TEC' => 1
];

$ioexpander_items = [
	// 'PRG_ALRM1'		=> 1,
	// 'PRG_ALRM2'		=> 1,
	// 'PRG_ALRM3'		=> 1,
	// 'DUMMY1'		=> 1,
	// 'DSP_VDDA17_EN'	=> 1,
	// 'ITLA_OIF_DIS_N'=> 1,
	// 'ITLA_OIF_SRQ_N'=> 1,
	// 'DUMMY2'		=> 1,
	// 'ITLA_OIF_RST_N'=> 1,
	// 'DSP_VDDIO18_EN'=> 1,
	// 'DSP_VDD_EN'	=> 1,
	// 'DUMMY3'		=> 1,
	// 'DSP_VDDA_EN'	=> 1,
	// 'UMODTEC_EN'	=> 1,
	// 'DSP_VDDM_EN'	=> 1,
	// 'DUMMY4'		=> 1
    
    // 'PRG_ALRM1' => 1,
    // 'PRG_ALRM2' => 1,
    // 'PRG_ALRM3' => 1,
    // 'DSP_RST_N' => 1,
    // 'DUMMY1' => 0,
    // 'ITLA_OIF_DIS_N' => 1,
    // 'ITLA_OIF_SRQ_N' => 1,
    // 'ITLA_OIF_MODSEL' => 1,
    // 'ITLA_OIF_RST_N' => 1,
    // 'UMODTEC_EN' => 1,
    // 'POT2_RST_N' => 1,
    // 'DUMMY2' => 0,
    // 'DUMMY3' => 0,
    // 'DUMMY4' => 0,
    // 'DUMMY5' => 0,
    // 'DUMMY6' => 0

	'LOW_PWR_SLAVE' => 1,
	'MCU_INT2_SLAVE' => 1,
	'AD5274_RST_N' => 1,
	'MCU2_SPI2_CS' => 1,
	'MCU_INT_SLAVE' => 1,
	'EN_DSP_VDD18' => 1,
	'EN_N4V' => 1,
	'UMOD_SPI_RST' => 1,
	'EN_DSP_VDDA' => 1,
	'EN_5V_RX' => 1,
	'EN_5V_TX' => 1,
	'EN_15V' => 1,
	'EN_DSP_VDDA12' => 1,
	'ICR_SD_N' => 1,
	'MC_AGC_SEL' => 1,
	'EN_DSP_VDDM' => 1,
	'EN_DSP_VDD' => 1,
	'EN_4V_DRV' => 1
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
	  <h3>GPIO - module</h3>
	  <div class="col-md-4">
	  	
			<table class="table table-hover table-condensed">

				<?php 
					foreach ($main_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'main_'. $key ?>">
							</span>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<?php if($value ==1) {?>
							<input  name = "cb_main" onclick="cb_main_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_main_'. $key ?>" type="checkbox">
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
						<i id="btn_get_main_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
			</table>
	  </div>
	  <div class="col-md-4">
	
	  	<table class="table table-hover table-condensed">

				<?php 
					foreach ($abc_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'abc_'. $key ?>">
							</span>
							<?php if($value ==1) {?>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<input  name = "cb_abc" onclick="cb_abc_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_abc_'. $key ?>" type="checkbox">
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
						<i id="btn_get_abc_loading" class="fa fa-refresh fa-spin fa-fw"></i>
						</button>
					</td>
				</tr>
			</table>
	  </div>
	  <div class="col-md-4">

	  	<table class="table table-hover table-condensed">

				<?php 
					foreach ($ioexpander_items as $key => $value) {
				?>
					<tr>
						<td width="60%">
							<?php echo $key; ?>
						</td>
						<td>
							<span id="<?php echo 'ioexpander_'. $key ?>">
							</span>
							<?php if($value ==1) {?>
							&nbsp;&nbsp;&nbsp;&nbsp;
							<input  name = "cb_ioexpander" onclick="cb_ioexpander_evt('<?php echo $key; ?>')" class="my_checkbox" id="<?php echo 'cb_ioexpander_'. $key ?>" type="checkbox">
							<?php } ?>
						</td>
					</tr>
				<?php		
					}
				?>

				<tr>
					<td colspan="2">
						<button class="btn btn-success" id="btn_get_ioexpander">
						Get
						<i id="btn_get_ioexpander_loading" class="fa fa-refresh fa-spin fa-fw"></i>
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

		function cb_main_evt(idx)
		{
			if ($("#cb_main_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_gpio.php?opt=set_gpio_main",
			{
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
				$("#main_" + idx).html(val);
			});
		}
			
		function cb_abc_evt(idx)
		{
			if ($("#cb_abc_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_gpio.php?opt=set_gpio_abc",
			{
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
				$("#abc_" + idx).html(val);
			});
		}

		function cb_ioexpander_evt(idx)
		{
			if ($("#cb_ioexpander_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_gpio.php?opt=set_gpio_ioexpander",
			{
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
				$("#ioexpander_" + idx).html(val);
			});
		}

		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();
			$("#btn_get_main_loading").hide();
			$("#btn_get_abc_loading").hide();
			$("#btn_get_ioexpander_loading").hide();

			function get_gpio_main()
			{
				url = "cgi/cgi_gpio.php?opt=get_gpio_main"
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
						$("#main_" + index).html(value);
						if(value == 1)
							$("#cb_main_" + index).prop("checked", true);
						else
							$("#cb_main_" + index).prop("checked", false);						
					});
					$("#btn_get_main_loading").hide();
				});
			}

			function get_gpio_abc()
			{
				url = "cgi/cgi_gpio.php?opt=get_gpio_abc"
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
						$("#abc_" + index).html(value);
						if(value == 1)
							$("#cb_abc_" + index).prop("checked", true);
						else
							$("#cb_abc_" + index).prop("checked", false);
					});
					$("#btn_get_abc_loading").hide();
				});
			}

			function get_gpio_ioexpander()
			{
				url = "cgi/cgi_gpio.php?opt=get_gpio_ioexpander"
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
						$("#ioexpander_" + index).html(value);
						if(value == 1)
							$("#cb_ioexpander_" + index).prop("checked", true);
						else
							$("#cb_ioexpander_" + index).prop("checked", false);
					});
					$("#btn_get_ioexpander_loading").hide();
				});
			}

			$("#btn_get_main").click(function () {
				$("#btn_get_main_loading").show();
				get_gpio_main();
			});

			$("#btn_get_abc").click(function () {
				$("#btn_get_abc_loading").show();
				get_gpio_abc();
			});

			$("#btn_get_ioexpander").click(function () {
				$("#btn_get_ioexpander_loading").show();
				get_gpio_ioexpander();
			});

		});

	</script>
</body>
</html>