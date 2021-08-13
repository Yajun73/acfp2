<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - ADC</title>
</head>

<body>
<?php
$adc_items = [
	// ['ICR_3V3_ADC', 'V'],
	// ['PI_XI', 'V'],
	// ['PI_YI', 'V'],
	// ['PI_YQ', 'V'],
	// ['RX_MPD_ADC', 'V'],
	// ['MPD_AC_ADC', 'V'],
	// ['PI_XQ', 'V'],
	// ['MOD_THERM_ADC', 'V'],
	// ['MPD_DC_ADC', 'V'],
	// ['DRV_4V_ADC', 'V'],
	// ['MCU1INTERNAL_TEMP', 'V'],
	// ['MCU1INTERNAL_VREFP', 'V'],
	// ['MCU1INTERNAL_PVDD', 'V'],
	// ['MCU1INTERNAL_IOVDD_2', 'V'],
	// ['MCU1INTERNAL_AVDD_2', 'V'],
	// ['MCU1INTERNAL_VREFN', 'V'],

	// ['GA_XI', 'V'],
	// ['GA_XQ', 'V'],
	// ['GA_YI', 'V'],
	// ['GA_YQ', 'V'],

	// ['CASE_THM_ADC', 'V'],
	// ['PCB_TEMP_ADC', 'V'],
	// ['IN_3V3_ADC', 'V'],
	// ['DUMMY1', 'V'],
	// ['DUMMY2', 'V'],
	// ['HW_VER_ADC', 'V'],

	// ['N15V_ADC', 'V'],
	// ['DRV_3V3_ADC', 'V'],
	// ['RX_5V_ADC', 'V'],
	// ['TX_5V_ADC', 'V'],
	// ['N2V5_ADC', 'V'],
	// ['DSP_VDD_ADC', 'V'],
	// ['DSP_VDDA_ADC', 'V'],
	// ['DSP_VDDA12_ADC', 'V'],
	// ['DSP_VDDIO18_ADC', 'V'],
	// ['DSP_VDDM_ADC', 'V'],
	// ['MZ_MPD1_DC_ADC', 'V'],
	// ['MZ_MPD1_AC_ADC', 'V']

	['TX_MPD_DC_ADC', 'V'],
	['TX_MPD_AC_ADC', 'V'],
	['DRV_4V_ADC', 'V'],
	['ICR_3V3_ADC', 'V'],
	['SOA_ADC1', 'V'],
	['SOA_ADC2', 'V'],
	['HW_VER_ADC', 'V'],
	['RX_MPD_ADC', 'V'],
	['PI_XI', 'V'],
	['PI_YI', 'V'],
	['PI_XQ', 'V'],
	['PI_YQ', 'V'],
	['CASE_THM_ADC', 'V'],
	['PCB_TEMP_ADC', 'V'],
	['MOD_THERM_ADC', 'V'],
	['MCU1INTERNAL_TEMP_SNS', 'V'],
	['MCU1INTERNAL_AVDD', 'V'],
	['MCU1INTERNAL_IOVDD0', 'V'],
	['MCU1INTERNAL_IOVDD1', 'V'],
	['GA_XI', 'V'],
	['GA_XQ', 'V'],
	['GA_YI', 'V'],
	['GA_YQ', 'V'],

	['ITEC', 'V'],
	['VTEC', 'V'],
	['IN_3V3_ADC', 'V'],

	['MZ_MPD_DC_ADC', 'V'],
	['DSP_VDD18_ADC', 'V'],
	['MZ_MPD_AC_ADC', 'V'],
	['DSP_VDDM_ADC', 'V'],
	['MCU_3V3_ADC', 'V'],
	['PWR_15V_ADC', 'V'],
	['DSP_VDD_ADC', 'V'],
	['TEC_3V3_ADC', 'V'],
	['DSP_VDDA12_ADC', 'V'],
	['DRV_3V3_ADC', 'V'],
	['N2V5_ADC', 'V'],
	['DSP_VDDA_ADC', 'V'],
	['RX_5V_ADC', 'V'],
	['TX_5V_ADC', 'V'],
	['MCU_1V8_ADC', 'V'],
	['MCU2INTERNAL_TEMP_SNS', 'V'],
	['MCU2INTERNAL_AVDD', 'V'],
	['MCU2INTERNAL_IOVDD0', 'V'],
	['MCU2INTERNAL_IOVDD1', 'V']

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
	  <div class="col-md-8">
	  	<h3>ADC Info</h3>
			<button id="btn_get_all" class="btn btn-primary pull-right" style="margin-bottom:10px">
			Get all
			<!--<i id="btn_get_all_loading" class="fa fa-refresh fa-spin fa-fw"></i>-->
			</button>
			<table id="t_adc" class="table table-hover table-condensed">
				<tr>
					<th>Net Name</th>
					<th>Unit</th>
					<!--
					<th>Pin description</th>
					<th>Pin number</th>
					<th>Reg #1 </th>
					<th>Reg #2</th>
					-->
					<th>Physical Value </th>
					<th>Hex Value</th>
					<th>Operate</th>
				</tr>
				
				<?php 
					foreach ($adc_items as $key => $value) {
				?>
					<tr>
						<?php 
							foreach ($value as $adc_item) {
						?>
						<td>
							<?php echo $adc_item; ?>
						</td>
						<?php		
							}
						?>
						<td id="<?php echo 'adc_phy_val_'. $key ?>"></td>
						<td id="<?php echo 'adc_hex_val_'. $key ?>"></td>
						<td>
							<button class="btn btn-success pull-right" onClick="btn_adc_evt(<?php echo $key?>, '<?php echo $value[0]?>')">
							Get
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


		function read_session_data()
		{
			for(idx = 0; idx < 57; idx++)
			{
				$("#adc_phy_val_" + idx).html(sessionStorage.getItem("adc_phy_val_" + idx));
				$("#adc_hex_val_" + idx).html(sessionStorage.getItem("adc_hex_val_" + idx));
			}
		}

		function btn_adc_evt(idx, item)
		{
			url = "cgi/cgi_adc.php?opt=get_adc" + "&item=" + item;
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
				cells = data.split(",");

				$("#adc_phy_val_" + idx).html(cells[0]);
				$("#adc_hex_val_" + idx).html(cells[1]);

				// save to session
				sessionStorage.setItem("adc_phy_val_" + idx, cells[0]);
				sessionStorage.setItem("adc_hex_val_" + idx, cells[1]);
			});
			
		}

		$(document).ready(function(){
			check_connect_status();
			read_session_data();

			//var tr_num = $('#t_adc tr').size();
			$('#btn_get_all').click(function(){
				var item = ''
				$('#t_adc tr').each(function(i, val){
					
					$(this).children('td').each(function(j){ 
						//alert("第"+(i)+"行，第"+(j)+"个td的值："+$(this).text());
						if(j == 0){
							item = $(this).text();
							//alert(i + ": " + item)
							return false;
						}

					});

					btn_adc_evt(i-1 ,item);
				});
				
			});

		});
	</script>

</body>
</html>