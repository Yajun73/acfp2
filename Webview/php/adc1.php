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
['ICR_VOA_BIAS_MON','V','0-4.2','14','n/a'],
['3V3_MON','V','3.135-3.465','14','n/a'],
['ICR_MON_PD_CURR_SEN','uA','0.003-200','14','n/a'],
['IC_DAC_SUPPLY_AMP_MON','A','0-10','14','n/a'],
['TX_VOA_BIAS_MON','V','0-6.5','14','n/a'],
['DRV_VD2_CURR_SEN','A','0-0.26','14','0-0.36'],
['DRV_VD3_CURR_SEN','A','0-0.54','14','0-0.84'],
['FPGA_1V8','V','1.71-1.89','14','n/a'],
['ADC_TRACE_~NE_DITHER_DC','V','0-1.64','14','n/a'],
['ADC_TRACE_~NE_DITHER_AC','V','0-0.25','14','n/a'],
['DRV_VD1_3V3','V','0-5.2','14','0-5.25'],
['FPGA_1V0','V','0.95-1.05','14','n/a'],
['5V_STEADY','V','4.75-5.25','14','n/a'],
['ABC_3V','V','n/a','14','n/a'],
['ABC_1V5','V','n/a','14','n/a'],
['DRV_VD2_5V','V','0-5.2','14','0-5.25'],
['DRV_VD3_5V','V','0-5.2','14','0-5.25'],
['REF_ADCDAC_3V0','V','2.97-3.03','14','n/a'],
['ADC_PCB_TEMP1','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP2','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP3','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP4','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP5','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP6','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP7','℃','100 ~ -10','14','n/a'],
['ADC_PCB_TEMP8','℃','100 ~ -10','14','n/a'],
['DRV_VPK1','V','0-3','12','n/a'],
['DRV_VPK2','V','0-3','12','n/a'],
['DRV_VPK3','V','0-3','12','n/a'],
['DRV_VPK4','V','0-3','12','n/a'],
['DSP_VDD_SEN','V','0.6-0.75','12','n/a'],
['DSP_VDDA_SEN','V','0.87-0.93','12','n/a'],
['DSP_VDDA18_SEN','V','1.75-1.85','12','n/a'],
['DSP_VDDIO18','V','1.75-1.85','12','n/a'],
['DSP_VDDM_SEN','V','0.78-0.82','12','n/a'],
['ICR_MCU1_PI_XI','V','0-2.5','12','n/a'],
['ICR_MCU1_PI_XQ','V','0-2.5','12','n/a'],
['ICR_MCU1_PI_YI','V','0-2.5','12','n/a'],
['ICR_MCU1_PI_YQ','V','0-2.5','12','n/a'],
['ADC_ICR_GC_TIA_GAIN_XI','V','0-3','12','n/a'],
['ADC_ICR_GC_TIA_GAIN_XQ','V','0-3','12','n/a'],
['ADC_ICR_GC_TIA_GAIN_YI','V','0-3','12','n/a'],
['ADC_ICR_GC_TIA_GAIN_YQ','V','0-3','12','n/a'],
['MZ_MPD_ADC_AC','V','0-3','16','n/a'],
['MZ_MPD_ADC_DC','V','0-3','16','n/a'],
['POW_ICR_TIA_3V3','V','3.135-3.465','16','n/a'],
['POW_XO_3V3','V','2.97-3.63','16','n/a'],
['3V3_ITLA','V','3.13-3.47','16','n/a'],
['LN_BIAS_SUPPLY_P','V','0-18','16','n/a']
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

	<span style="font-size:36">ADC Info</span>
	<div class="row">
	  <div class="col-md-12">
			<button id="btn_get_all" class="btn btn-success pull-right" style="margin-bottom:10px">
			Get all
			<!--<i id="btn_get_all_loading" class="fa fa-refresh fa-spin fa-fw"></i>-->
			</button>
			<table id="t_adc" class="table table-hover table-condensed">
				<tr>
					<th>ID</th>
					<th>Unit</th>
					<th>Range(MACOM)</th>
					<th>Resolution</th>
					<th>Range(INPHI)</th>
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
							<button class="btn btn-success" onClick="btn_adc_evt(<?php echo $key?>, '<?php echo $value[0]?>')">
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
			});
			
		}

		$(document).ready(function(){
			check_connect_status();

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