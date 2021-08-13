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
	// ['TX_VOA_DAC', 'V'],
	// ['UMOD_TEMP_DAC', 'V'],
	// ['DRV_4V_DAC', 'V'],

	// ['OA_XI', 'V'],
	// ['OA_XQ', 'V'],
	// ['OA_YI', 'V'],
	// ['OA_YQ', 'V'],

	// ['RX_VOA1_DAC', 'V'],
	// ['RX_LOS_TH_DAC', 'V'],

	// ['TRACE_R', 'V'],

	// ['PH_XI_AC_DAC', 'V'],
	// ['PH_XQ_AC_DAC', 'V'],
	// ['PH_YI_AC_DAC', 'V'],
	// ['PH_YQ_AC_DAC', 'V'],
	// ['PH_XP_AC_DAC', 'V'],
	// ['PH_YP_AC_DAC', 'V'],
	// ['MOD_VBX_DAC', 'V'],
	// ['MOD_VBY_DAC', 'V'],

	// ['PH_XI_DAC', 'V'],
	// ['PH_XQ_DAC', 'V'],
	// ['PH_XP_DAC', 'V'],
	// ['PH_YI_DAC', 'V'],
	// ['PH_YQ_DAC', 'V'],
	// ['PH_YP_DAC', 'V'],
	// ['EQ_XP_DAC', 'V'],
	// ['EQ_YP_DAC', 'V'],

	// ['ABC_VGA_R', 'V']

	['TX_VOA_DAC', 'V'],
	['DRV_4V_DAC', 'V'],
	['TEC_DAC', 'V'],

	['OA_XI', 'V'],
	['OA_XQ', 'V'],
	['OA_YI', 'V'],
	['OA_YQ', 'V'],

	['SOA_DAC', 'V'],
	['RX_VOA_DAC', 'V'],

	['TRACE_R', 'V'],

	['RX_LOS_TH_DAC', 'V'],
	['MOD_VBX_DAC', 'V'],
	['MOD_VBY_DAC', 'V'],
	['PH_XI_AC_DAC', 'V'],
	['PH_XQ_AC_DAC', 'V'],
	['PH_YI_AC_DAC', 'V'],
	['PH_YQ_AC_DAC', 'V'],
	['PH_XP_AC_DAC', 'V'],
	['PH_YP_AC_DAC', 'V'],

	['PH_XI_DAC', 'V'],
	['PH_XQ_DAC', 'V'],
	['PH_XP_DAC', 'V'],
	['PH_YI_DAC', 'V'],
	['PH_YQ_DAC', 'V'],
	['PH_YP_DAC', 'V'],
	['EQ_XP_DAC', 'V'],
	['EQ_YP_DAC', 'V'],

	['ABC_VGA_R', 'V']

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
	  		<h3>DAC Setting</h3>
	  		<button id="btn_get_all" class="btn btn-success pull-right" style="margin-bottom:10px">Get all</button>
			<table id="t_dac" class="table table-hover table-condensed">
				<tr>
					<th>Net Name</th>
					<th>Unit</th>
					<!--
					<th>Pin description</th>
					<th>Reg #1 </th>
					<th>Reg #2</th>
					-->
					<th>Physical Value </th>
					<th>Hex Value</th>
					<th><span class="pull-right">Operate</span></th>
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
							<span class="pull-right">
							<button class="btn btn-success" onClick="btn_dac_evt_get(<?php echo $key?>, '<?php echo $value[0]?>')">
							Get
							</button>
							&nbsp;&nbsp;
							<button class="btn btn-primary" onClick="btn_dac_evt_set(<?php echo $key?>, '<?php echo $value[0]?>')">
							Set
							</button>
							</span>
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
			for(idx = 0; idx < 31; idx++)
			{
				$("#dac_phy_val_" + idx).val(sessionStorage.getItem("dac_phy_val_" + idx));
				$("#dac_hex_val_" + idx).val(sessionStorage.getItem("dac_hex_val_" + idx));
			}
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

				// save to session
				sessionStorage.setItem("dac_phy_val_" + idx, cells[0]);
				sessionStorage.setItem("dac_hex_val_" + idx, cells[1]);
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
		read_session_data();
	</script>

</body>
</html>