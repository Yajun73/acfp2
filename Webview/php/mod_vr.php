<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">



	<title>Webview</title>
</head>

<?php
$global_alarm_summary = 
[
	['0xB018','1','RO','15','GLB_ALRM Assertion Status'],
	['0xB018','1','RO','14','Host Lane Fault and Status Summary'],
	['0xB018','1','RO','13','Network Lane Fault and Status Summary'],
	['0xB018','1','RO','12','Network Lane Alarm and Warning 1 Summary'],
	['0xB018','1','RO','11','Module Alarm and Warning 2 Summary'],
	['0xB018','1','RO','10','Module Alarm and Warning 1 Summary'],
	['0xB018','1','RO','9','Module Fault Summary'],
	['0xB018','1','RO','8','Module General Status Summary'],
	['0xB018','1','RO','7','Module State Summary'],
	['0xB018','1','RO','6','Network Lane Alarm1 and Warning 2 Summary'],
	['0xB018','1','RO','5','Network/Host Alarm Status Summary'],
	['0xB018','1','RO','4','Module Extended Functions Status Summary'],
	['0xB018','1','RO','3','Vendor Specific FAWS'],
	['0xB018','1','RO','2','Reserved'],
	['0xB018','1','RO','1','Reserved'],
	['0xB018','1','RO','0','Soft GLB ALRM Test Status']
];

$module_general_status_enable = 
[
	['0xB029','1','RW','15','GLB ALRM Master Enable'],
	['0xB029','1','RO','14','Reserved'],
	['0xB029','1','RW','13','HW Interlock Enable'],
	['0xB029','1','RO','12','Reserved'],
	['0xB029','1','RO','11','Reserved'],
	['0xB029','1','RW','10','Loss of REFCLK Input Enable'],
	['0xB029','1','RW','9','TX_JITTER_PLL_LOL Enable'],
	['0xB029','1','RW','8','TX_CMU_LOL Enable'],
	['0xB029','1','RW','7','TX_LOSF Enable'],
	['0xB029','1','RW','6','TX_HOST_LOL Enable'],
	['0xB029','1','RW','5','RX_LOS Enable'],
	['0xB029','1','RW','4','RX_NETWORK_LOL Enable'],
	['0xB029','1','RW','3','Out of Alignment Enable'],
	['0xB029','1','RW','2','Performance Monitor Interval Complete Enable'],
	['0xB029','1','RO','1','Reserved'],
	['0xB029','1','RO','0','Reserved']
];

$module_alarm_and_warnings_1_enable = 
[
	['0xB02B','1','RO','15','Reserved'],
	['0xB02B','1','RO','14','Reserved'],
	['0xB02B','1','RO','13','Reserved'],
	['0xB02B','1','RO','12','Reserved'],
	['0xB02B','1','RW','11','Mod Temp Hi Alarm Enable'],
	['0xB02B','1','RW','10','Mod Temp Hi Warning Enable'],
	['0xB02B','1','RW','9','Mod Temp Low Warning Enable'],
	['0xB02B','1','RW','8','Mod Temp Low Alarm Enable'],
	['0xB02B','1','RW','7','Mod Vcc High Alarm Enable'],
	['0xB02B','1','RW','6','Mod Vcc High Warning Enable'],
	['0xB02B','1','RW','5','Mod Vcc Low Warning Enable'],
	['0xB02B','1','RW','4','Mod Vcc Low Alarm Enable'],
	['0xB02B','1','RW','3','Mod SOA Bias High Alarm Enable'],
	['0xB02B','1','RW','2','Mod SOA Bias High Warning Enable'],
	['0xB02B','1','RW','1','Mod SOA Bias Low Warning Enable'],
	['0xB02B','1','RW','0','Mod SOA Bias Low Alarm Enable']
];

$network_lane_alarm_and_warning_1_summary = 
[
	['0xB019','1','RO','15','Lane n Alarm and Warning 15 Summary'],
	['0xB019','1','RO','14','Lane n Alarm and Warning 14 Summary'],
	['0xB019','1','RO','13','Lane n Alarm and Warning 13 Summary'],
	['0xB019','1','RO','12','Lane n Alarm and Warning 12 Summary'],
	['0xB019','1','RO','11','Lane n Alarm and Warning 11 Summary'],
	['0xB019','1','RO','10','Lane n Alarm and Warning 10 Summary'],
	['0xB019','1','RO','9','Lane n Alarm and Warning 9 Summary'],
	['0xB019','1','RO','8','Lane n Alarm and Warning 8 Summary'],
	['0xB019','1','RO','7','Lane n Alarm and Warning 7 Summary'],
	['0xB019','1','RO','6','Lane n Alarm and Warning 6 Summary'],
	['0xB019','1','RO','5','Lane n Alarm and Warning 5 Summary'],
	['0xB019','1','RO','4','Lane n Alarm and Warning 4 Summary'],
	['0xB019','1','RO','3','Lane n Alarm and Warning 3 Summary'],
	['0xB019','1','RO','2','Lane n Alarm and Warning 2 Summary'],
	['0xB019','1','RO','1','Lane n Alarm and Warning 1 Summary'],
	['0xB019','1','RO','0','Lane 0 Alarm and Warning 0 Summary']
];

$network_lane_fault_and_status_summary = 
[
	['0xB01A','1','RO','15','Lane 15 Fault and Status Summary'],
	['0xB01A','1','RO','14','Lane 14 Fault and Status Summary'],
	['0xB01A','1','RO','13','Lane 13 Fault and Status Summary'],
	['0xB01A','1','RO','12','Lane 12 Fault and Status Summary'],
	['0xB01A','1','RO','11','Lane 11 Fault and Status Summary'],
	['0xB01A','1','RO','10','Lane 10 Fault and Status Summary'],
	['0xB01A','1','RO','9','Lane 9 Fault and Status Summary'],
	['0xB01A','1','RO','8','Lane 8 Fault and Status Summary'],
	['0xB01A','1','RO','7','Lane 7 Fault and Status Summary'],
	['0xB01A','1','RO','6','Lane 6 Fault and Status Summary'],
	['0xB01A','1','RO','5','Lane 5 Fault and Status Summary'],
	['0xB01A','1','RO','4','Lane 4 Fault and Status Summary'],
	['0xB01A','1','RO','3','Lane 3 Fault and Status Summary'],
	['0xB01A','1','RO','2','Lane 2 Fault and Status Summary'],
	['0xB01A','1','RO','1','Lane 1 Fault and Status Summary'],
	['0xB01A','1','RO','0','Lane 0 Fault and Status Summary']
];


$host_lane_fault_and_status_summary = 
[
	['0xB01B','1','RO','15','Lane 15 Fault and Status Summary'],
	['0xB01B','1','RO','14','Lane 14 Fault and Status Summary'],
	['0xB01B','1','RO','13','Lane 13 Fault and Status Summary'],
	['0xB01B','1','RO','12','Lane 12 Fault and Status Summary'],
	['0xB01B','1','RO','11','Lane 11 Fault and Status Summary'],
	['0xB01B','1','RO','10','Lane 10 Fault and Status Summary'],
	['0xB01B','1','RO','9','Lane 9 Fault and Status Summary'],
	['0xB01B','1','RO','8','Lane 8 Fault and Status Summary'],
	['0xB01B','1','RO','7','Lane 7 Fault and Status Summary'],
	['0xB01B','1','RO','6','Lane 6 Fault and Status Summary'],
	['0xB01B','1','RO','5','Lane 5 Fault and Status Summary'],
	['0xB01B','1','RO','4','Lane 4 Fault and Status Summary'],
	['0xB01B','1','RO','3','Lane 3 Fault and Status Summary'],
	['0xB01B','1','RO','2','Lane 2 Fault and Status Summary'],
	['0xB01B','1','RO','1','Lane 1 Fault and Status Summary'],
	['0xB01B','1','RO','0','Lane 0 Fault and Status Summary']
];


$module_fault_status_enable = 
[
	['0xB02A','1','RO','15','Reserved'],
	['0xB02A','1','RO','14','Reserved'],
	['0xB02A','1','RO','13','Reserved'],
	['0xB02A','1','RO','12','Reserved'],
	['0xB02A','1','RO','11','Reserved'],
	['0xB02A','1','RO','10','Reserved'],
	['0xB02A','1','RO','9','Reserved'],
	['0xB02A','1','RW','8','Module Thermal Shutdown Fault Latch Enable'],
	['0xB02A','1','RO','7','Reserved'],
	['0xB02A','1','RW','6','PLD or Flash Initialization Fault Enable'],
	['0xB02A','1','RW','5','Power Supply Fault Enable'],
	['0xB02A','1','RO','4','Reserved'],
	['0xB02A','1','RO','3','Reserved'],
	['0xB02A','1','RO','2','Reserved'],
	['0xB02A','1','RW','1','Checksum Fault Enable'],
	['0xB02A','1','RO','0','Reserved']
];

$module_general_control = 
[
	['0xB010','1','RW','15','Soft Module Reset'],
	['0xB010','1','RW','14','Soft Module Low Power'],
	['0xB010','1','RW','13','Soft TX Disable'],
	['0xB010','1','RW','12','Soft PRG_CNTL3 Control'],
	['0xB010','1','RW','11','Soft PRG_CNTL2 Control'],
	['0xB010','1','RW','10','Soft PRG_CNTL1 Control'],
	['0xB010','1','RW','9','Soft GLB_ALRM Test'],
	['0xB010','1','RW','8','Processor Reset'],
	['0xB010','1','RO','7','Reserved'],
	['0xB010','1','RO','6','Reserved'],
	['0xB010','1','RO','5','TX_DIS Pin State'],
	['0xB010','1','RO','4','MOD_LOPWR Pin State'],
	['0xB010','1','RO','3','PRG_CNTL3 Pin State'],
	['0xB010','1','RO','2','PRG_CNTL2 Pin State'],
	['0xB010','1','RO','1','PRG_CNTL1 Pin State'],
	['0xB010','1','RO','0','Reserved']
];

$module_state_enable = 
[
	['0xB028','1','RO','15','Reserved'],
	['0xB028','1','RO','14','Reserved'],
	['0xB028','1','RO','13','Reserved'],
	['0xB028','1','RO','12','Reserved'],
	['0xB028','1','RO','11','Reserved'],
	['0xB028','1','RO','10','Reserved'],
	['0xB028','1','RO','9','Reserved'],
	['0xB028','1','RW','8','High-Power-down State Enable'],
	['0xB028','1','RW','7','TX-Turn-off State Enable'],
	['0xB028','1','RW','6','Fault State Enable'],
	['0xB028','1','RW','5','Ready State Enable'],
	['0xB028','1','RW','4','TX-Turn-on State Enable'],
	['0xB028','1','RW','3','TX-Off State Enable'],
	['0xB028','1','RW','2','High-Power-up State Enable'],
	['0xB028','1','RW','1','Low-Power State Enable'],
	['0xB028','1','RW','0','Initialize State Enable']
];


?>
<body>

	<?php include 'menu.php' ?>

<!-- 	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>  -->

	<div class="row">
	<?php 
			$yaml = file_get_contents('./AlrmReg.yaml');
			$arr = yaml_parse($yaml);
			$regStr = strtoupper(dechex($arr[$i][":Reg Addr"][0]));
	?>
	<div class="col-md-12" style="padding-bottom: 10px;">
		<a name="top">
		<div class="col-md-12">
		
		<?php 
			for ($i=0; $i<count($arr);$i++)
			{
				
		?>
				<a class="label label-info" href="<?="#reg".$i?>"><?=$regStr?></a>
		<?php
			}
		?>

			&nbsp;&nbsp;
			<i class='glyphicon glyphicon-stop status_green'></i>&nbsp;deassert
			&nbsp;&nbsp;
			<i class='glyphicon glyphicon-stop status_red'></i>&nbsp;assert
		</div>
		</a>
	</div>

	<div class="col-md-12">
		<?php 
			for ($i=0; $i<count($arr);$i++)
			{
				$regName = $arr[$i][":Reg Name"]." (".$regStr." )";
		?>
				<div class="col-md-4">
					<div class="panel panel-default">
					<div class="panel-heading">
						<a name="<?="reg".$i?>"  href="#" id="<?="btn_".$i?>"><?=$regName?></a>
					</div>
						<table class="table table-condensed">
						<?php
							$bitsArr =  $arr[$i][":Bits"];
							foreach ($bitsArr as $row) {
						?>
						<tr>
								<td width="3%">
								<?php
									$regAddr0 = $arr[$i][":Reg Addr"][0]; 
									$id0 = "cb_reg".$i."_".$regAddr0."_".$row[":Index"];
									if($row[":Access"] == 'RO') {
								?>
								<input id="<?= $id0 ?>" class="my_checkbox1" type="checkbox" hidden>
								<?php } else { ?>
								<input id="<?=$id0 ?>" onclick="cb_evt('<?=$regAddr0?>','<?=$id0 ?>')" class="my_checkbox1" type="checkbox">
								<?php } ?>
							</td>
							<td width="15%">
							<?php  if($row[":Name"] == 'Reserved') { ?>
								<i class='glyphicon glyphicon-stop status_gray'></i>
								<i class='glyphicon glyphicon-stop status_gray'></i>
							<?php } else { 
								$regAddr1 = $arr[$i][":Reg Addr"][1]; 
								$id1 = "cb_reg".$i."_".$regAddr1."_".$row[":Index"];
								$regAddr2 = $arr[$i][":Reg Addr"][2]; 
								$id2 = "cb_reg".$i."_".$regAddr2."_".$row[":Index"];
							?>
								<i id="<?= $id1 ?>" class='glyphicon glyphicon-stop'></i>
								<i id="<?= $id2 ?>" class='glyphicon glyphicon-stop'></i>
							<?php } ?>
							</td>
							<td class="td_txt">
								<?= $row[":Name"] ?>
							</td>
						</tr>
						<?php } ?>
						</table>	
					</div>
				</div>
		<?php
			}
		?>
	  

	  




	<!-- // ------------------------------>

	<br><br>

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

		function cb_evt(reg,idx)
		{
			var prefix = reg.substr(2, 4).toLowerCase();
			if ($("#cb_"+ prefix + "_"+ idx).is(':checked')) 
				val = 1;
			else
				val = 0;
			//alert(idx + ": " +val);

			$.post("cgi/cgi_reg.php?opt=set_reg",
			{
				reg:reg,
				idx:idx,
				val:val
			},
			    function(data,status){
				console.log("data: " + data);
			});
		}
		

		function get_reg()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB029"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b029_" + index).attr("checked", true);
					else
						$("#cb_b029_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB023"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						//$("#abc_" + index).html(value);
						if(value == 1)
							$("#class_b023_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b023_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01D"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							//$("#abc_" + index).html(value);
							if(value == 1)
								$("#class_b01d_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01d_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
			//alert('get b029 ...');
		}

		function get_reg1()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB018"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					//$("#abc_" + index).html(value);
					if(value == 1)
						$("#class_b018_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b018_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg2()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB02b"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b02b_" + index).attr("checked", true);
					else
						$("#cb_b02b_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB025"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b025_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b025_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01F"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b01f_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01f_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}

		function get_reg3()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB019"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b019_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b019_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg4()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01A"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b01a_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b01a_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg5()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01B"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b01b_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b01b_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg6()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB02A"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b02a_" + index).attr("checked", true);
					else
						$("#cb_b02a_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB024"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b024_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b024_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB01E"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b01e_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b01e_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}
		
		function get_reg7()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB010"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b010_" + index).attr("checked", true);
					else
						$("#cb_b010_" + index).attr("checked", false);
				});

				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#class_b010_" + index).attr("class", "glyphicon glyphicon-stop status_red");
					else
						$("#class_b010_" + index).attr("class", "glyphicon glyphicon-stop status_green");
				});			
			});
		}

		function get_reg8()
		{
			url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB028"
			$.get(url, function(data, status){
				d = JSON.parse(data)
				//console.log(d)
				$.each(d,function(index,value){
					if(value == 1)
						$("#cb_b028_" + index).attr("checked", true);
					else
						$("#cb_b028_" + index).attr("checked", false);
				});

				url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB022"
				$.get(url, function(data, status){
					d = JSON.parse(data)
					//console.log(d)
					$.each(d,function(index,value){
						if(value == 1)
							$("#class_b022_" + index).attr("class", "glyphicon glyphicon-stop status_red");
						else
							$("#class_b022_" + index).attr("class", "glyphicon glyphicon-stop status_green");
					});	

					url = "cgi/cgi_reg.php?opt=get_reg&reg=0xB016"
					$.get(url, function(data, status){
						d = JSON.parse(data)
						//console.log(d)
						$.each(d,function(index,value){
							if(value == 1)
								$("#class_b016_" + index).attr("class", "glyphicon glyphicon-stop status_red");
							else
								$("#class_b016_" + index).attr("class", "glyphicon glyphicon-stop status_green");
						});			
					});

				});
			});
		}


		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			$("#btn_b029_get").click(function(){
				get_reg();
			});

			$("#btn_b018_get").click(function(){
				get_reg1();
			});

			$("#btn_b02b_get").click(function(){
				get_reg2();
			});

			$("#btn_b019_get").click(function(){
				get_reg3();
			});
			
			$("#btn_b01a_get").click(function(){
				get_reg4();
			});

			$("#btn_b01b_get").click(function(){
				get_reg5();
			});

			$("#btn_b02a_get").click(function(){
				get_reg6();
			});

			$("#btn_b010_get").click(function(){
				get_reg7();
			});

			$("#btn_b028_get").click(function(){
				get_reg8();
			});


		});
	</script>

</body>
</html>