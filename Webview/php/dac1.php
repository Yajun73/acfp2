<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - DAC</title>
</head>
<body>

<?php
$dac_items = [
['ABC_IQ_XI_DITHER','V','0-3','16','n/a'],
['ABC_IQ_XQ_DITHER','V','0-3','16','n/a'],
['ABC_IQ_XP_DITHER','V','0-3','16','n/a'],
['ABC_IQ_YI_DITHER','V','0-3','16','n/a'],
['ABC_IQ_YQ_DITHER','V','0-3','16','n/a'],
['ABC_IQ_YP_DITHER','V','0-3','16','n/a'],
['DAC_DRV_VGAIN_1','V','0-2.5','12','0.2-2.5'],
['DAC_DRV_VC_3','V','0-1.6','12','0-1.5'],
['DAC_DRV_VGAIN_3','V','0-2.5','12','0.2-2.5'],
['DAC_DRV_VGAIN_4','V','0-2.5','12','0.2-2.5'],
['DAC_DRV_VC_1','V','0-1.4','12','0-1.3'],
['DRV_DRV_VC_4','V','0-1.4','12','0-1.3'],
['DRV_DRV_VC_2','V','0-1.4','12','0-1.3'],
['DAC_DRV_VGAIN_2','V','0-2.5','12','0.2-2.5'],
['CONT_DAC_DRV_VG3_4','V','0-1.76','12','0-2.94'],
['CONT_DAC_DRV_VG3_1','V','0-1.76','12','0-2.94'],
['DAC_DRV_VG2_1','V','0-2.4','12','NONE'],
['CONT_DAC_DRV_VG3_3','V','0-1.76','12','0-2.94'],
['DAC_DRV_VG2_3','V','0-2.4','12','NONE'],
['DAC_DRV_VG2_2','V','0-2.4','12','NONE'],
['CONT_DAC_DRV_VG3_2','V','0-1.76','12','0-2.94'],
['DAC_DRV_VG2_4','V','0-2.4','12','NONE'],
['DAC_ICR_OA_XI','V','0-3','12','n/a'],
['DAC_ICR_OA_YQ','V','0-3','12','n/a'],
['DAC_ICR_OA_YI','V','0-3','12','n/a'],
['DAC_ICR_OA_XQ','V','0-3','12','n/a'],
['CONT_DAC_ICRVOA_BIAS','V','0-2.8','12','n/a'],
['DAC_RX_LOS_THRESHOLD','V','0-3','12','n/a'],
['DRV_VD3_DA_CTRL','V','0-1.47','12','n/a'],
['DRV_VD2_DA_CTRL','V','0-1.74','12','n/a'],
['DAC_TXVOA_BIAS','V','0-2.5','12','n/a']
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

	<span style="font-size:36">DAC Setting</span>
	<div class="row">
	  <div class="col-md-12">
	  		<button id="btn_get_all" class="btn btn-success pull-right" style="margin-bottom:10px">Get all</button>
			<table id="t_dac" class="table table-hover table-condensed">
				<tr>
					<th>ID</th>
					<th>Unit</th>
					<th>Range（MACOM）</th>
					<th>Resolution</th>
					<th>Rang（INPHI）</th>

					<!--
					<th>Pin description</th>
					<th>Reg #1 </th>
					<th>Reg #2</th>
					-->
					<th>Physical Value </th>
					<th>Hex Value</th>
					<th>Operate</th>
				</tr>		
				
				<?php 
					foreach ($dac_items as $key => $value) {
				?>
					<tr>
						<?php 
							foreach ($value as $dac_item) {
						?>
						<td>
							<?php echo $dac_item; ?>
						</td>
						<?php		
							}
						?>
						<td>
							<input type="text" id="<?php echo 'dac_phy_val_'. $key ?>">
						</td>
						<td>
							<input readonly style="background-color:#eee" type="text" id="<?php echo 'dac_hex_val_'. $key ?>">
						</td>
						<td>
							<button class="btn btn-success" onClick="btn_dac_evt_get(<?php echo $key?>, '<?php echo $value[0]?>')">
							Get
							</button>
							&nbsp;&nbsp;
							<button class="btn btn-primary" onClick="btn_dac_evt_set(<?php echo $key?>, '<?php echo $value[0]?>')">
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

		function btn_dac_evt_get(idx,item)
		{
			url = "cgi/cgi_dac.php?opt=get_dac" + "&item=" + item;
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
				cells = data.split(",");

				$("#dac_phy_val_" + idx).val(cells[0]);
				$("#dac_hex_val_" + idx).val(cells[1]);
			});
		}

		function btn_dac_evt_set(idx,item)
		{
			dac_phy_val = $("#dac_phy_val_" + idx).val();
			if(dac_phy_val=="")
			{
				alert("Invalid value.");
				return false;
			}

			url = "cgi/cgi_dac.php?opt=set_dac" + "&item=" + item + "&dac_phy_val=" + dac_phy_val;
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


		$('#btn_get_all').click(function(){
			var item = ''
			$('#t_dac tr').each(function(i){      
				$(this).children('td').each(function(j){ 
					//alert("第"+(i+1)+"行，第"+(j+1)+"个td的值："+$(this).text()+"。");
					if(j == 0){
						item = $(this).text();
						//alert(i + ": " + item)
						return false;
					 }
				});
				
				btn_dac_evt_get(i-1 , item);
			});
		});

		check_connect_status();
	</script>

</body>
</html>