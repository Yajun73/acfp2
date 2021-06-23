<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview - DAC</title>
	<style type="text/css">

	</style>
</head>
<body>


<?php
// $hardware_signal_pins = [
// 		['MCU_PRG_CNTL1','TRXIC_RSTn'],
// 		['MCU_PRG_CNTL2','Hardware interlock'],
// 		['MCU_PRG_CNTL3','Hardware interloc'],
// 		['MCU_TX_DIS','TX disable'],
// 		['MCU_MOD_LOPWR','Module low power'],
// 		['MOD_RSTn','Module reset'],
// 		['PRG_ALRM3','HIPWR_ON'],
// 		['PRG_ALRM2','MOD_READY'],
// 		['PRG_ALRM1','MOD_FAULT'],
// 		['RX_LOS','Receiver loss of signal'],
// 		['MOD_ABS','Module absent'],
// 		['GLB_ALRMn','Global alarm']
// 	];

// //ADC check
// $adc_checks = [
// 		['CASE_THM_ADC','Case Temp'],
// 		['PCB_THM_ADC','PCB Temp']
// 	];

// //Host Interface
// $host_ifs = [
// 		['MDIO','Main MCU'],
// 	];


// Line side loopback	DSP line side self-loopback	
// Host side loopback	loopback paths include DSP host side RX，DSP host side TX，and hoat board RF	

?>

	<?php include 'menu.php' ?>

	<div class="row">
<!-- 		<div class="col-md-3">
		<table class="table table-condensed">
			<//?//php foreach ($hardware_signal_pins as $hardware_signal_pin) {?>
			<tr>
				<td style="font-size:14px"><//?//= $hardware_signal_pin[0] ?></td>
				<td style="font-size:12px;color:#ccc"><//?//= $hardware_signal_pin[1] ?></td>
				<td>
					<i id="test_<//?//= $hardware_signal_pin[0] ?>" class="glyphicon glyphicon-stop status_gray" style="font-size:32"></i>
				</td>
			</tr>
		<//?//php } ?>
		</table>
		</div>

		<div class="col-md-3">
		<table class="table table-condensed">
			<//?//php foreach ($adc_checks as $adc_check) {?>
			<tr>
				<td style="font-size:14px"><//?//= $adc_check[0] ?></td>
				<td style="font-size:12px;color:#ccc"><//?//= $adc_check[1] ?></td>
				<td>
					<i id="test_<//?//= $adc_check[0] ?>" class="glyphicon glyphicon-stop status_gray" style="font-size:32"></i>
				</td>
			</tr>
		<//?//php } ?>
		</table>
		</div>

		<div class="col-md-3">
		<table class="table table-condensed">
			<//?//php foreach ($host_ifs as $host_if) {?>
			<tr>
				<td style="font-size:14px"><//?//= $host_if[0] ?></td>
				<td style="font-size:12px;color:#ccc"><//?//= $host_if[1] ?></td>
				<td>
					<i id="test_<//?//= $host_if[0] ?>" class="glyphicon glyphicon-stop status_gray" style="font-size:32"></i>
				</td>
			</tr>
		<//?//php } ?>
		</table>
		</div> -->
		<div class="col-md-6">
		<h3>Test Report</h3>
		<textarea cols="120" rows="22" id="test_report" readonly="true" style="background: #FFFFCC">
		</textarea>
		</div>
	</div>

	<br>
	<div class="row">
		<div class="col-md-3">
			<button onclick="btn_test()" class="btn btn-success">
				Test PCBA GPIO 
			&nbsp;&nbsp;
			<i id="btn_get_loading" class="fa fa-refresh fa-spin fa-fw"></i>
			</button>

		</div>
	</div>
	<br>
	<nav class="navbar navbar-default">
	<p class="text-center" style="margin-top:15px; color:#ccc">
		NeoPhotonics &copy; <?php echo date("Y") ?> 
	</p>
	</nav>
	
	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">

		function jump_last_line()
		{
			var d = window.top.document.getElementById("test_report").scrollHeight;
			window.top.document.getElementById("test_report").scrollTop = d;
		}


		function btn_test()
		{
			$("#btn_get_loading").show();
			url = "cgi/cgi_pcba_test.php?opt=btn_test";
			$.get(url, function(data, status){

				console.log(data);
				// $('#test_report').html(data);
				d = JSON.parse(data);
				report = '';
				for(i = 0; i<d.length; i++)
				{
					report += d[i].replace(/\/n/g, '<br>');
				}
				console.log(report);

				$("#test_report").html(report);

				// $("#test_report", window.top.document).append(data.replace(/\n/g, "\r\n"));

				//Jump to the last line
				jump_last_line();
				$("#btn_get_loading").hide();
			});
		}

		$(document).ready(function(){
			$("#btn_get_loading").hide();

		})

	</script>

</body>
</html>